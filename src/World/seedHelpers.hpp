#pragma once

#include <cmath>
#include <cstdint>
#include <raylib.h>

// ==== seed hashing ==== //
constexpr uint32_t HASH_MULTIPLIER = 0x45d9f3bu;
constexpr uint32_t SECOND_STREAM   = 0x9e3779b9u;  // odd const; keeps y != x
constexpr uint32_t OFFSET_STEPS = 1000;  // offsets land in 0..100 in 0.1 steps
constexpr float OFFSET_DIVISOR  = 10.0f;

// Scrambles the bits so nearby seeds give unrelated results.
inline uint32_t mixBits(uint32_t x) {
  x ^= x >> 16;
  x *= HASH_MULTIPLIER;
  x ^= x >> 16;
  x *= HASH_MULTIPLIER;
  x ^= x >> 16;
  return x;
}

inline Vector2 hashSeed(uint32_t seed) {
  uint32_t hashX = mixBits(seed);
  uint32_t hashY = mixBits(seed ^ SECOND_STREAM);

  return Vector2{static_cast<float>(hashX % OFFSET_STEPS) / OFFSET_DIVISOR,
                 static_cast<float>(hashY % OFFSET_STEPS) / OFFSET_DIVISOR};
}

// ==== day length ==== //
constexpr uint32_t DAY_STREAM_A =
    0x85ebca6bu;  // each stream must differ, or the average stops being a bell
constexpr uint32_t DAY_STREAM_B    = 0xc2b2ae35u;
constexpr uint32_t DAY_STREAM_C    = 0x27d4eb2fu;
constexpr float UNIT_FLOAT_SCALE   = 1.0f / 16777216.0f;  // 1 / 2^24
constexpr float MIN_DAY_MINUTES    = 10.0f;
constexpr float DAY_RANGE_MINUTES  = 20.0f;  // min + range = 30, mean = 20
constexpr float SECONDS_PER_MINUTE = 60.0f;

// Maps a hash to [0, 1); the top 24 bits fit a float exactly, so 1.0 can't
// appear.
inline float hashToUnit(uint32_t hash) {
  return static_cast<float>(hash >> 8) * UNIT_FLOAT_SCALE;
}

// Bell-shaped day length in seconds (10 to 30 minutes, mean 20) from the
// average of three hashes.
inline float hashDayLength(uint32_t seed) {
  float a       = hashToUnit(mixBits(seed ^ DAY_STREAM_A));
  float b       = hashToUnit(mixBits(seed ^ DAY_STREAM_B));
  float c       = hashToUnit(mixBits(seed ^ DAY_STREAM_C));
  float average = (a + b + c) / 3.0f;

  return (MIN_DAY_MINUTES + DAY_RANGE_MINUTES * average) * SECONDS_PER_MINUTE;
}

// ==== sky colour ==== //
// Each channel needs its own stream, and none may repeat a day-length stream.
constexpr uint32_t SKY_STREAM_HUE        = 0x165667b1u;
constexpr uint32_t SKY_STREAM_SATURATION = 0x61c88647u;
constexpr uint32_t SKY_STREAM_VALUE      = 0x7feb352du;
constexpr float MIN_SKY_HUE              = 200.0f;  // cyan is 180, so skip it
constexpr float MAX_SKY_HUE              = 249.0f;
constexpr float SKY_HUE_RANGE            = MAX_SKY_HUE - MIN_SKY_HUE;
constexpr float MIN_SKY_SATURATION       = 0.25f;
constexpr float SKY_SATURATION_RANGE     = 0.5f;  // 0.25 to 0.75, never neon
constexpr float MIN_SKY_VALUE            = 0.6f;
constexpr float SKY_VALUE_RANGE          = 0.35f;  // 0.6 to 0.95, never murky

// Mid-day sky colour: azure to blue, saturation and brightness kept moderate.
inline Color hashSkyColour(uint32_t seed) {
  float hueUnit        = hashToUnit(mixBits(seed ^ SKY_STREAM_HUE));
  float saturationUnit = hashToUnit(mixBits(seed ^ SKY_STREAM_SATURATION));
  float valueUnit      = hashToUnit(mixBits(seed ^ SKY_STREAM_VALUE));

  return ColorFromHSV(
      MIN_SKY_HUE + SKY_HUE_RANGE * hueUnit,
      MIN_SKY_SATURATION + SKY_SATURATION_RANGE * saturationUnit,
      MIN_SKY_VALUE + SKY_VALUE_RANGE * valueUnit);
}

// ==== ground colour ==== //
constexpr uint32_t GROUND_STREAM_HUE  = 0x1f83d9abu;
constexpr float MIN_GROUND_HUE        = 12.0f;  // rust
constexpr float MAX_GROUND_HUE        = 40.0f;  // sand
constexpr float GROUND_HUE_RANGE      = MAX_GROUND_HUE - MIN_GROUND_HUE;
constexpr float DUST_DARK_SATURATION  = 0.58f;
constexpr float DUST_DARK_VALUE       = 0.6f;
constexpr float DUST_LIGHT_SATURATION = 0.62f;
constexpr float DUST_LIGHT_VALUE      = 0.75f;
constexpr float ROCK_SATURATION       = 0.35f;
constexpr float ROCK_VALUE            = 0.26f;

struct GroundColours {
  Color dustDark;
  Color dustLight;
  Color rockColour;
  Color dustColour;
};

// One hue for every colour, so the dust and rock always match.
inline GroundColours hashGroundColours(uint32_t seed) {
  float hueUnit = hashToUnit(mixBits(seed ^ GROUND_STREAM_HUE));
  float hue     = MIN_GROUND_HUE + GROUND_HUE_RANGE * hueUnit;

  Color dustDark   = ColorFromHSV(hue, DUST_DARK_SATURATION, DUST_DARK_VALUE);
  Color dustLight  = ColorFromHSV(hue, DUST_LIGHT_SATURATION, DUST_LIGHT_VALUE);
  Color rockColour = ColorFromHSV(hue, ROCK_SATURATION, ROCK_VALUE);

  return GroundColours{dustDark, dustLight, rockColour,
                       ColorLerp(dustDark, dustLight, 0.5)};
}

// ==== cloud origin ==== //
// x and y need different streams, or every origin lies on the diagonal x == y.
constexpr uint32_t CLOUD_STREAM_X = 0xbb67ae85u;
constexpr uint32_t CLOUD_STREAM_Y = 0xa54ff53au;

// Where the clouds start in noise units; same 0..100 range as hashSeed.
inline Vector2 hashCloudOrigin(uint32_t seed) {
  uint32_t hashX = mixBits(seed ^ CLOUD_STREAM_X);
  uint32_t hashY = mixBits(seed ^ CLOUD_STREAM_Y);

  return Vector2{static_cast<float>(hashX % OFFSET_STEPS) / OFFSET_DIVISOR,
                 static_cast<float>(hashY % OFFSET_STEPS) / OFFSET_DIVISOR};
}

// ==== ship position ==== //
constexpr uint32_t SHIP_STREAM_ANGLE    = 0x510e527fu;
constexpr uint32_t SHIP_STREAM_DISTANCE = 0x9b05688bu;
// TEMP REMOVE BEFORE BRANCH FINISHES
constexpr float MIN_SHIP_DISTANCE_M     = 10.0f;  // past the fog at spawn
constexpr float SHIP_DISTANCE_RANGE_M   = 5.0f;  // 200 to 300 m away

// Where the wreck lies (x, z), on the -X side: the game starts with the sun at +X.
inline Vector2 hashShipPosition(uint32_t seed) {
  float angleUnit    = hashToUnit(mixBits(seed ^ SHIP_STREAM_ANGLE));
  float distanceUnit = hashToUnit(mixBits(seed ^ SHIP_STREAM_DISTANCE));

  float angle    = PI * (0.5f + angleUnit);  // 90 to 270 degrees from +X
  float distance = MIN_SHIP_DISTANCE_M + SHIP_DISTANCE_RANGE_M * distanceUnit;

  return Vector2{distance * std::cos(angle), distance * std::sin(angle)};
}
