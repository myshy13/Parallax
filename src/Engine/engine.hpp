#pragma once

#include "Assets/assets.hpp"
#include "Camera/viewpoint.hpp"
#include "Cutscene/cutscene.hpp"
#include "Cutscene/cutsceneRunner.hpp"
#include "Cutscene/track.hpp"
#include "Debug/debug.hpp"
#include "Debug/frameTimings.hpp"
#include "Input/input.hpp"
#include "Player/player.hpp"
#include "Renderer/renderer.hpp"
#include "World/world.hpp"
#include <optional>
#include <raylib.h>

struct EngineConfig {
  int width{1280};
  int height{720};

  const char *title{"Parallax"};

  int targetFps  = 0;  // 0 means automatic (raylib handles it)
  double fixedDt = 1.0 / 60.0;

  unsigned flags = FLAG_VSYNC_HINT;
};

struct Window {
  explicit Window(const EngineConfig &conf);
  ~Window() { CloseWindow(); }

  // copy protection
  Window(const Window &)            = delete;
  Window &operator=(const Window &) = delete;
};

class Engine {
public:
  explicit Engine(const EngineConfig &conf);

  // copy protection
  Engine(const Engine &)            = delete;
  Engine &operator=(const Engine &) = delete;

  void run();

private:
  Window window;  // must stay first
  Assets assets;
  Renderer renderer;

  World world;

  Debug debug;
  Player player;

  Input input;
  Camera3D camera;
  FrameTimings timings;

  CutsceneRunner cutscenes;
  Cutscene startCutscene{4.0f, {}};
  std::optional<Cutscene> pendingCutscene{startCutscene};
};