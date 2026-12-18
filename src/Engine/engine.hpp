#pragma once

#include "Assets/assets.hpp"
#include "Cutscene/cutscene.hpp"
#include "Cutscene/cutsceneRunner.hpp"
#include "Debug/debug.hpp"
#include "Debug/frameTimings.hpp"
#include "Input/input.hpp"
#include "Objects/objects.hpp"
#include "Player/player.hpp"
#include "Renderer/renderer.hpp"
#include "World/world.hpp"
#include <optional>
#include <raylib.h>

struct EngineConfig {
  int width{1280};
  int height{720};

  const char *title{"Parallax"};

  int targetFps  = 0;  // 0 means no cap (VSync or the browser can still limit it)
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
  void frame();  // one update and draw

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
  std::optional<Cutscene> pendingCutscene;

  float viewRadius{CUTSCENE_VIEW_RADIUS_M};

  // ==== debug toggles ==== //
  bool freecam{false};
};