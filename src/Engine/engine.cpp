#include "engine.hpp"
#include "Camera/viewpoint.hpp"
#include "Cutscene/cutscene.hpp"
#include "Debug/debug.hpp"
#include "Debug/frameTimings.hpp"
#include "Input/inputSource.hpp"
#include "Input/inputState.hpp"
#include "Player/player.hpp"
#include "Renderer/renderer.hpp"
#include "World/world.hpp"
#include <algorithm>
#include <optional>
#include <raylib.h>
#include <raymath.h>

// Longest step the simulation takes; a longer frame runs slow, not in one jump.
constexpr float MAX_STEP_SECONDS = 0.05f;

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

  // ==== starting cutscene ==== //
  const float yaw = -101.3f * DEG2RAD;  // faces the low sun at the start
  startCutscene.camera.add(
      0.0f,
      Viewpoint{{-196, 5, -39}, QuaternionFromEuler(-89 * DEG2RAD, yaw, 0)});
  startCutscene.camera.add(
      3.0f,
      Viewpoint{{196, 50, 39}, QuaternionFromEuler(-45 * DEG2RAD, yaw, 0)});
  startCutscene.camera.add(
      5.0f,
      Viewpoint{{588, 50, 118}, QuaternionFromEuler(-5 * DEG2RAD, yaw, 0)});
  startCutscene.camera.add(
      6.0f, Viewpoint{{637, 50, 127}, QuaternionFromEuler(0, yaw, 0)});

  pendingCutscene = startCutscene;
}

void Engine::run() {
  DisableCursor();

  while (!WindowShouldClose()) {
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
    Viewpoint view{};
    if (cutscenes.active()) {
      if (input.pressed(Action::SkipCutscene)) {
        cutscenes.skip();
      } else {
        cutscenes.update(dt);
      }
      view = cutscenes.getViewpoint().value_or(player.getViewpoint());
    } else {
      // only update the player outside of a cutscene
      player.update(dt, world.getGravity());
      view = player.getViewpoint();
    }
    float viewRadius =
        cutscenes.active() ? CUTSCENE_VIEW_RADIUS_M : VIEW_RADIUS_M;
    world.update(dt, view.position, viewRadius);
    view.applyTo(camera);
    renderer.setTint(view.tint);
    debug.update();
    timings.update = msSince(start);

    // ==== cutscene object poses ==== //
    world.resetPoses();
    for (const ObjectPose &p : cutscenes.getObjectPoses()) {
      world.setPose(p.object, p.pose);
    }

    // ==== upload ==== //
    start = GetTime();
    player.draw();
    world.draw();
    timings.submit = msSince(start);

    // ==== draw ==== //
    renderer.flush(camera, timings, [this]() { debug.drawBoxes(); });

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
}
