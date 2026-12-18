// Tests that the wreck always lands out of sight of the player's spawn.
#include "World/seedHelpers.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <raylib.h>

constexpr uint32_t SEED_COUNT = 100;
// Fog is solid 180 m from spawn, plus about 10 m for half the ship.
constexpr float FAR_ENOUGH_M = 190.0f;
// The seeds must spread the wreck around, not put it in one place.
constexpr float MIN_SPREAD_M = 100.0f;

int main() {
  int fails  = 0;
  float minZ = INFINITY;
  float maxZ = -INFINITY;

  for (uint32_t seed = 0; seed < SEED_COUNT; seed++) {
    Vector2 position = hashShipPosition(seed);
    float distance   = std::hypot(position.x, position.y);
    minZ             = std::min(minZ, position.y);
    maxZ             = std::max(maxZ, position.y);

    if (!(distance >= FAR_ENOUGH_M)) {
      fails++;
      std::printf("FAIL seed %u: wreck is only %.1f m from spawn\n", seed,
                  distance);
    }
  }

  if (!(maxZ - minZ >= MIN_SPREAD_M)) {
    fails++;
    std::printf("FAIL: wrecks only spread over %.1f m\n", maxZ - minZ);
  }

  std::printf("%u seeds, %d failures\n", SEED_COUNT, fails);
  return fails > 0 ? 1 : 0;
}
