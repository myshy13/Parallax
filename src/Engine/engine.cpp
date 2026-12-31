#include "engine.hpp"
#include "Camera/viewpoint.hpp"
#include "Cutscene/cutscene.hpp"
#include "Cutscene/scenes.hpp"
#include "Debug/debug.hpp"
#include "Debug/frameTimings.hpp"
#include "Input/inputSource.hpp"
#include "Input/inputState.hpp"
#include "Platform/platform.hpp"
#include "Player/player.hpp"
#include "Renderer/renderer.hpp"
#include "World/world.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <optional>
#include <raylib.h>

// Longest step the simulation takes; a longer frame runs slow, not in one jump.
constexpr float MAX_STEP_SECONDS = 0.05f;
// Share of the gap to the target view radius left after each 1/60 s.
constexpr float VIEW_RADIUS_KEEP = 0.95f;

Window::Window(const EngineConfig &conf) {
  SetConfigFlags(conf.flags);
  InitWindow(conf.width, conf.height, conf.title);
  if (conf.targetFps > 0) SetTargetFPS(conf.targetFps);

#ifndef __EMSCRIPTEN__
  ChangeDirectory(GetApplicationDirectory());
#endif

  // window sizing
  int monitor = GetCurrentMonitor();
  int width   = GetMonitorWidth(monitor);
  int height  = GetMonitorHeight(monitor);
  SetWindowSize(width, height);

  SetWindowPosition(0, 0);

  SetExitKey(KEY_NULL);
}

Engine::Engine(const EngineConfig &conf)
    : window(conf),
      renderer(),
      world(renderer),
      debug(player, input, world),
      player(renderer, assets, input, world),
      input(makeInputSource()) {
  camera = {
      {10.0f, 10.0f, 10.0f}, {0, 0, 0}, {0, 1, 0}, 100.0f, CAMERA_PERSPECTIVE};

  pendingCutscene = crashCutscene(player.getViewpoint(), world.getShipPose());
}

void Engine::run() {
  DisableCursor();

  // a C callback can't be a method, so Engine goes through as userData
  runMainLoop([](void *engine) { static_cast<Engine *>(engine)->frame(); },
              this);
}

void Engine::frame() {
  if (pendingCutscene.has_value()) {
    cutscenes.start(pendingCutscene.value());
    pendingCutscene.reset();
  }
  if (input.pressed(Action::Click) && !IsCursorHidden()) DisableCursor();
  float frameTime = GetFrameTime();
  float dt        = std::min(frameTime, MAX_STEP_SECONDS);
  // ==== update ==== //
  double start = GetTime();
  input.update();
  Viewpoint view;
  if (input.pressed(Action::ToggleFreecam)) {
    freecam = !freecam;
    // if freecam was just turned on
    if (freecam) {
      camera.up = UP;
    }
  }
  if (cutscenes.active()) {
    if (input.pressed(Action::SkipCutscene)) {
      cutscenes.skip();
    } else {
      cutscenes.update(dt);
    }
    view = cutscenes.getViewpoint().value_or(player.getViewpoint());
  } else {
    // only update the player outside a cutscene
    player.update(dt, world.getGravity(), !freecam);
    view = player.getViewpoint();
  }
  const float targetRadius =
      cutscenes.active() ? CUTSCENE_VIEW_RADIUS_M : VIEW_RADIUS_M;
  const float keep = powf(VIEW_RADIUS_KEEP, dt * 60.0f);
  viewRadius = targetRadius + (viewRadius - targetRadius) * keep;
  if (freecam) {
    UpdateCamera(&camera, CAMERA_FREE);
  } else {
    view.applyTo(camera);
  }
  // after the camera moves, so chunks load around this frame's camera
  world.update(dt, player.getPosition(), camera.position, viewRadius);
  renderer.setTint(view.tint);
  debug.update();
  timings.update = msSince(start);

  // ==== cutscene object poses ==== //
  world.resetPoses();
  // during poses
  for (const ObjectPose &p : cutscenes.getObjectPoses()) {
    world.setPose(p.object, p.pose);
  }
  // ==== cutscene objects and items ==== //
  for (const GroundPlacement &p : cutscenes.takeAfterPoses()) {
    world.placeOnGround(p.object, p.position, p.yaw);
  }
  for (const ItemHandout &handout : cutscenes.takeDueItems()) {
    // TODO: full-inventory rule when picking up exists (VISION.md); a bug until then
    [[maybe_unused]] const bool given = player.giveItem(handout.item);
    assert(given);
  }

  // ==== upload ==== //
  start = GetTime();
  if (!cutscenes.active()) player.draw();
  world.draw();
  timings.submit = msSince(start);

  // ==== draw ==== //
  renderer.flush(camera, timings, [this]() { debug.drawBoxes(camera.position); });

  BeginDrawing();
  ClearBackground(BLACK);

  const Texture2D &renderTexture = renderer.getRenderTexture();
  DrawTexturePro(renderTexture,
                 {0, 0, static_cast<float>(renderTexture.width),
                  -static_cast<float>(renderTexture.height)},
                 {0, 0, static_cast<float>(GetScreenWidth()),
                  static_cast<float>(GetScreenHeight())},
                 {0, 0}, 0.0f, WHITE);

  // ==== overlays ==== //
  debug.drawOverlays(frameTime, timings, renderer.getShadowDepth());
  start = GetTime();
  EndDrawing();
  timings.present = msSince(start);
}
