#pragma once

#include "frameTimings.hpp"
#include "Input/input.hpp"
#include "Player/player.hpp"
#include "World/world.hpp"
#include <deque>
#include <raylib.h>

constexpr int AVERAGE_FRAMETIME_COUNT = 30;
constexpr float SECS_PER_DAY          = 86400.0f;
constexpr float TIMING_SMOOTHING      = 0.1f;  // weight of the newest frame

class Debug {
private:
  const Player &player;
  float speed{0.0f};

  bool enabled{false};

  std::deque<float> lastFrametimes = {};  // last dts
  FrameTimings averageTimings{};          // running averages, in ms
  float averageOther{};  // frame time not covered by the timed sections, in ms

  const Input &input;
  const World &world;

public:
  Debug(const Player &player, const Input &input, const World &world);
  void drawOverlays(float dt, const FrameTimings &timings,
                    const Texture2D &shadowMap);
  void drawBoxes(Vector3 cameraPos);
  void update();
};