#include "debug.hpp"
#include "Input/inputState.hpp"
#include "Items/items.hpp"
#include "Player/player.hpp"
#include "Raylib/collision.hpp"
#include "frameTimings.hpp"
#include <algorithm>
#include <cmath>
#include <deque>
#include <iomanip>
#include <numeric>
#include <optional>
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <sstream>

Debug::Debug(const Player &player, const Input &input, const World &world)
    : player(player), input(input), world(world) {}

void Debug::update() {
  speed = Vector3Length(player.getVel());
  if (input.pressed(Action::OpenDebug)) enabled = !enabled;
};

float getAverage(const std::deque<float> &ar) {
  auto sum = std::accumulate(ar.begin(), ar.end(), 0.0f);
  return sum / ar.size();
}

void Debug::drawOverlays(float dt, const FrameTimings &timings,
                         const Texture2D &shadowMap) {
  lastFrametimes.push_front(dt);

  auto smooth = [](float &average, float value) {
    average += (value - average) * TIMING_SMOOTHING;
  };
  FrameTimings &avg = averageTimings;
  smooth(avg.update, timings.update);
  smooth(avg.submit, timings.submit);
  smooth(avg.batching, timings.batching);
  smooth(avg.sky, timings.sky);
  smooth(avg.meshes, timings.meshes);
  smooth(avg.present, timings.present);
  smooth(avg.shadows, timings.shadows);
  avg.drawCalls = timings.drawCalls;
  float timed   = timings.update + timings.submit + timings.batching +
                  timings.sky + timings.meshes + timings.present +
                  timings.shadows;
  smooth(averageOther, dt * 1000 - timed);

  while (lastFrametimes.size() > AVERAGE_FRAMETIME_COUNT)
    lastFrametimes.pop_back();
  if (!enabled) return;

  int fps = GetFPS();

  int ROW          = 0;
  Vector2 startPos = {10, 10};

  int ROW_HEIGHT = 30;
  int FONTSIZE   = 20;

  float normalTime = std::clamp(world.getDayPhase(), 0.0f, 1.0f);
  int totalSeconds = static_cast<int>(std::round(normalTime * SECS_PER_DAY));
  if (totalSeconds >= SECS_PER_DAY) {
    totalSeconds = 0;
  }
  int hours   = totalSeconds / 3600;
  int minutes = (totalSeconds % 3600) / 60;
  int seconds = totalSeconds % 60;
  std::stringstream worldTime{};

  worldTime << std::setfill('0') << std::setw(2) << hours << ":" << std::setw(2)
            << minutes << ":" << std::setw(2) << seconds;

  auto drawText = [&](const char *text, Color c = WHITE) {
    DrawText(text, startPos.x, startPos.y + ROW * ROW_HEIGHT, FONTSIZE, c);
    ROW++;
  };

  drawText(TextFormat("Speed: %.2f", speed));
  drawText(TextFormat("FPS: %i", fps));
  drawText(TextFormat("Frame time (MS): %.2f", dt * 1000));
  drawText(TextFormat("Average frame time (MS): %.2f",
                      getAverage(lastFrametimes) * 1000));
  drawText(TextFormat("Update (MS): %.2f", avg.update));
  drawText(TextFormat("Submit (MS): %.2f", avg.submit));
  drawText(TextFormat("Batching (MS): %.2f", avg.batching));
  drawText(TextFormat("Sky draw (MS): %.2f", avg.sky));
  drawText(TextFormat("Mesh draw (MS): %.2f", avg.meshes));
  drawText(TextFormat("EndDrawing (MS): %.2f", avg.present));
  drawText(TextFormat("Other (MS): %.2f", averageOther));
  drawText(TextFormat("Mesh batches: %i", avg.drawCalls));
  drawText(TextFormat("Shadows (MS): %.2f", avg.shadows));
  drawText(TextFormat("World Day Phase: %.3f", world.getDayPhase()));
  drawText(TextFormat("World Day length: %.1f", world.getDayLength()));
  drawText(TextFormat("Current Time (24hrs): %s", worldTime.str().c_str()));
  drawText("Inventory Slots:");
  drawText(TextFormat(" Selected: %i", player.getSelectedSlot() + 1));
  const Inventory &inventory = player.getInventory();
  for (int i = 0; i < INVENTORY_SLOTS; i++) {
    const std::optional<Item> &slot = inventory[i];
    const char *name = slot.has_value() ? itemName(slot->type) : "-";
    drawText(TextFormat(" Slot %i: %s", i + 1, name));
  }

  // shadow map
  constexpr float SHADOW_MAP_DISPLAY_SIZE = 150;
  constexpr float SHADOW_MAP_MARGIN       = 10;  // to the edge of the screen

  DrawTexturePro(
      shadowMap, {0, 0, (float)shadowMap.width, (float)-shadowMap.height},
      {GetScreenWidth() - SHADOW_MAP_DISPLAY_SIZE - SHADOW_MAP_MARGIN,
       SHADOW_MAP_MARGIN, SHADOW_MAP_DISPLAY_SIZE, SHADOW_MAP_DISPLAY_SIZE},
      {0, 0}, 0.0f, WHITE);
}

void Debug::drawBoxes() {
  if (!enabled) return;
  // visual overlays
  constexpr Color LINES_COLOUR = WHITE;
  // Radius per metre of distance; about 1 px at the render resolution.
  constexpr float LINES_RADIUS_PER_METRE = 0.005f;
  Vector3 viewPos                        = player.getViewpoint().position;

  for (const OBB &o : world.getColliders()) {
    DrawOBB(o, LINES_COLOUR, viewPos, LINES_RADIUS_PER_METRE);
  }
  rlEnd();
}
