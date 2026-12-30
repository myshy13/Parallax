// Tests that Sharp keys move at one speed and Smooth keys still ease.
#include "Camera/viewpoint.hpp"
#include "Cutscene/track.hpp"
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <raylib.h>
#include <raymath.h>
#include <vector>

struct Key {
  float time;
  Vector3 value;
  KeyShape shape;
};

constexpr KeyShape SMOOTH = KeyShape::Smooth;
constexpr KeyShape SHARP  = KeyShape::Sharp;

// Rounding only: values stay under 100 m and speeds under 50 m/s.
constexpr float ROUNDING_M = 1e-4f;
// How far through a segment to sample, close to both ends included.
constexpr float FRACTIONS[] = {0.0f,  0.001f, 0.1f,   0.25f, 0.5f,
                               0.75f, 0.9f,   0.999f, 1.0f};
// From rest, the speed over a tiny step is almost none of the average speed.
constexpr float REST_STEP     = 0.001f;
constexpr float REST_FRACTION = 0.05f;
// Just outside a key, and far outside the track.
constexpr float JUST_OUTSIDE_S = 0.001f;
constexpr float FAR_OUTSIDE_S  = 1000.0f;

// The fall: 40 m down in 2 s, drifting sideways, then still for 3 s.
constexpr Vector3 FALL_START = {10.0f, 42.0f, -6.0f};
constexpr Vector3 LANDING    = {14.0f, 2.0f, -9.0f};
constexpr float FALL_START_S = 1.0f;
constexpr float LANDING_S    = 3.0f;
constexpr float HOLD_END_S   = 6.0f;

int checks = 0;
int fails  = 0;

// ==== helpers ==== //

void check(bool passed, const char *name) {
  checks++;
  if (!passed) {
    fails++;
    std::printf("FAIL %s\n", name);
  }
}

void checkNear(Vector3 got, Vector3 want, float t, const char *name) {
  bool near = std::fabs(got.x - want.x) <= ROUNDING_M &&
              std::fabs(got.y - want.y) <= ROUNDING_M &&
              std::fabs(got.z - want.z) <= ROUNDING_M;
  check(near, name);
  if (!near) {
    std::printf("  at %.4f s: got (%f, %f, %f), want (%f, %f, %f)\n", t,
                got.x, got.y, got.z, want.x, want.y, want.z);
  }
}

float distanceBetween(Vector3 a, Vector3 b) {
  return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
}

Track<Vector3> makeTrack(const std::vector<Key> &keys) {
  Track<Vector3> track;
  for (const Key &key : keys) {
    track.add(key.time, key.value, key.shape);
  }
  return track;
}

// Checks the segment from keys[first] to the next key is a straight line.
void checkSteady(const std::vector<Key> &keys, std::size_t first,
                 const char *name) {
  Track<Vector3> track = makeTrack(keys);
  Key from             = keys[first];
  Key to               = keys[first + 1];
  for (float fraction : FRACTIONS) {
    float t      = from.time + (to.time - from.time) * fraction;
    float done   = (t - from.time) / (to.time - from.time);
    Vector3 want = {from.value.x + (to.value.x - from.value.x) * done,
                    from.value.y + (to.value.y - from.value.y) * done,
                    from.value.z + (to.value.z - from.value.z) * done};
    checkNear(track.sample(t), want, t, name);
  }
}

// Checks the track leaves its first key, and reaches its last, at rest.
void checkGentleEnds(const std::vector<Key> &keys, const char *startName,
                     const char *endName) {
  Track<Vector3> track = makeTrack(keys);
  Key first            = keys.front();
  Key second           = keys[1];
  Key beforeLast       = keys[keys.size() - 2];
  Key last             = keys.back();

  float startStep  = (second.time - first.time) * REST_STEP;
  float startMoved = distanceBetween(track.sample(first.time + startStep),
                                     first.value);
  float startLimit = distanceBetween(second.value, first.value) * REST_STEP *
                     REST_FRACTION;
  check(startMoved <= startLimit, startName);

  float endStep  = (last.time - beforeLast.time) * REST_STEP;
  float endMoved = distanceBetween(track.sample(last.time - endStep),
                                   last.value);
  float endLimit = distanceBetween(last.value, beforeLast.value) * REST_STEP *
                   REST_FRACTION;
  check(endMoved <= endLimit, endName);
}

// ==== behaviours 1 and 2 ==== //

void testSteadySpeed() {
  checkSteady({{FALL_START_S, FALL_START, SHARP}, {LANDING_S, LANDING, SHARP}},
              0, "1: two Sharp keys alone are one straight line");
  checkSteady({{0.0f, {}, SHARP}, {4.0f, {8.0f, -20.0f, 1.0f}, SHARP}}, 0,
              "1: straight line from zero time and value");
}

void testNeighboursDoNotMatter() {
  std::vector<Key> landing = {{FALL_START_S, FALL_START, SHARP},
                              {LANDING_S, LANDING, SHARP},
                              {HOLD_END_S, LANDING, SHARP}};
  checkSteady(landing, 0, "2: fall keeps its speed until landing");
  checkSteady(landing, 1, "2: completely still after landing");

  std::vector<Key> takeOff = {{0.0f, LANDING, SHARP},
                              {2.0f, LANDING, SHARP},
                              {3.0f, FALL_START, SHARP}};
  checkSteady(takeOff, 0, "2: completely still before moving off");
  checkSteady(takeOff, 1, "2: moves off at full speed");

  std::vector<Key> bounce = {{0.0f, {0.0f, 30.0f, 0.0f}, SHARP},
                             {1.0f, {5.0f, 0.0f, 2.0f}, SHARP},
                             {5.0f, {7.0f, 12.0f, -4.0f}, SHARP}};
  checkSteady(bounce, 0, "2: steady before reversing");
  checkSteady(bounce, 1, "2: steady after reversing at another speed");

  std::vector<Key> smoothOutside = {{0.0f, {-30.0f, 80.0f, 25.0f}, SMOOTH},
                                    {FALL_START_S, FALL_START, SHARP},
                                    {LANDING_S, LANDING, SHARP},
                                    {3.5f, {-20.0f, 60.0f, 40.0f}, SMOOTH}};
  checkSteady(smoothOutside, 1, "2: steady between Smooth neighbours");

  std::vector<Key> smoothInside = {{0.0f, {0.0f, 40.0f, 0.0f}, SHARP},
                                   {1.0f, {3.0f, 10.0f, 0.0f}, SHARP},
                                   {2.0f, {50.0f, 70.0f, -8.0f}, SMOOTH},
                                   {4.0f, {6.0f, 5.0f, 9.0f}, SHARP},
                                   {7.0f, {6.0f, 5.0f, 9.0f}, SHARP}};
  checkSteady(smoothInside, 0, "2: steady before a Smooth segment");
  checkSteady(smoothInside, 3, "2: still after a Smooth segment");
}

// ==== behaviour 3 ==== //

void testGentleEnds() {
  checkGentleEnds({{0.0f, {}, SMOOTH}, {2.0f, {10.0f, -4.0f, 6.0f}, SMOOTH}},
                  "3: two Smooth keys start from rest",
                  "3: two Smooth keys come to rest");
  checkGentleEnds({{0.0f, {}, SMOOTH},
                   {1.0f, {10.0f, 5.0f, -3.0f}, SMOOTH},
                   {4.0f, {30.0f, 8.0f, 2.0f}, SMOOTH}},
                  "3: three Smooth keys start from rest",
                  "3: three Smooth keys come to rest");
  checkGentleEnds({{0.0f, {}, SMOOTH},
                   {1.0f, {10.0f, 5.0f, -3.0f}, SHARP},
                   {4.0f, {30.0f, 8.0f, 2.0f}, SMOOTH}},
                  "3: starts from rest towards a Sharp key",
                  "3: comes to rest after a Sharp key");
  checkGentleEnds({{0.0f, {}, SMOOTH},
                   {1.0f, {0.0f, 40.0f, 0.0f}, SHARP},
                   {2.0f, {5.0f, 2.0f, 0.0f}, SHARP},
                   {4.0f, {15.0f, 2.0f, 8.0f}, SMOOTH}},
                  "3: starts from rest before a steady segment",
                  "3: comes to rest after a steady segment");
}

// ==== behaviours 4, 5 and 6 ==== //

// Every shape in every place, with uneven times and values.
const std::vector<Key> MIXED = {{0.5f, {1.0f, 20.0f, -3.0f}, SMOOTH},
                                {1.0f, {4.0f, 12.0f, 5.0f}, SMOOTH},
                                {3.0f, {-7.0f, 30.0f, 8.0f}, SHARP},
                                {3.5f, {-2.0f, 3.0f, 8.0f}, SHARP},
                                {6.0f, {9.0f, 3.0f, -11.0f}, SMOOTH}};

std::vector<Key> withShapesSwapped(std::vector<Key> keys) {
  for (Key &key : keys) {
    key.shape = key.shape == SHARP ? SMOOTH : SHARP;
  }
  return keys;
}

void testDefaultIsSmooth() {
  Track<Vector3> implied;
  for (const Key &key : MIXED) {
    if (key.shape == SMOOTH) {
      implied.add(key.time, key.value);
    } else {
      implied.add(key.time, key.value, key.shape);
    }
  }
  Track<Vector3> stated = makeTrack(MIXED);
  for (std::size_t i = 0; i + 1 < MIXED.size(); i++) {
    for (float fraction : FRACTIONS) {
      float t = MIXED[i].time + (MIXED[i + 1].time - MIXED[i].time) * fraction;
      checkNear(implied.sample(t), stated.sample(t), t,
                "4: no shape is the same as Smooth");
    }
  }
}

void checkKeysAndOutside(const std::vector<Key> &keys, const char *keyName,
                         const char *beforeName, const char *afterName) {
  Track<Vector3> track = makeTrack(keys);
  for (const Key &key : keys) {
    checkNear(track.sample(key.time), key.value, key.time, keyName);
  }
  for (float outside : {JUST_OUTSIDE_S, FAR_OUTSIDE_S}) {
    float before = keys.front().time - outside;
    float after  = keys.back().time + outside;
    checkNear(track.sample(before), keys.front().value, before, beforeName);
    checkNear(track.sample(after), keys.back().value, after, afterName);
  }
}

void testKeysAndOutside() {
  checkKeysAndOutside(MIXED, "5: goes through each key, Smooth ends",
                      "6: holds the first value before a Smooth key",
                      "6: holds the last value after a Smooth key");
  checkKeysAndOutside(withShapesSwapped(MIXED),
                      "5: goes through each key, Sharp ends",
                      "6: holds the first value before a Sharp key",
                      "6: holds the last value after a Sharp key");
  checkKeysAndOutside({{2.0f, LANDING, SMOOTH}}, "5: one Smooth key",
                      "6: before one Smooth key", "6: after one Smooth key");
  checkKeysAndOutside({{2.0f, LANDING, SHARP}}, "5: one Sharp key",
                      "6: before one Sharp key", "6: after one Sharp key");
}

// ==== behaviour 7 ==== //

void testOnlyPositionIsSharp() {
  const Viewpoint from{FALL_START, QuaternionIdentity(), BLACK};
  const Viewpoint to{LANDING, QuaternionFromEuler(1.0f, 0.0f, 0.0f), WHITE};
  Track<Viewpoint> sharp;
  Track<Viewpoint> smooth;
  sharp.add(FALL_START_S, from, SHARP);
  sharp.add(LANDING_S, to, SHARP);
  smooth.add(FALL_START_S, from, SMOOTH);
  smooth.add(LANDING_S, to, SMOOTH);

  for (float fraction : FRACTIONS) {
    float t        = FALL_START_S + (LANDING_S - FALL_START_S) * fraction;
    float done     = (t - FALL_START_S) / (LANDING_S - FALL_START_S);
    Viewpoint got  = sharp.sample(t);
    Viewpoint want = smooth.sample(t);
    checkNear(got.position, Vector3Lerp(FALL_START, LANDING, done), t,
              "7: position is steady between Sharp keys");
    check(QuaternionEquals(got.rotation, want.rotation),
          "7: rotation still eases between Sharp keys");
    check(ColorIsEqual(got.tint, want.tint),
          "7: tint still eases between Sharp keys");
  }
}

// ==== schema ==== //

void testEmptyAndEnd() {
  Track<Vector3> track;
  check(track.empty(), "schema: a new track is empty");
  check(track.end() == 0.0f, "schema: an empty track ends at 0");
  track.add(FALL_START_S, FALL_START, SHARP);
  check(!track.empty(), "schema: not empty with one key");
  check(track.end() == FALL_START_S, "schema: ends at its only key");
  track.add(LANDING_S, LANDING);
  check(track.end() == LANDING_S, "schema: ends at its last key");
}

int main() {
  testSteadySpeed();
  testNeighboursDoNotMatter();
  testGentleEnds();
  testDefaultIsSmooth();
  testKeysAndOutside();
  testOnlyPositionIsSharp();
  testEmptyAndEnd();

  std::printf("%d checks, %d failures\n", checks, fails);
  return fails > 0 ? 1 : 0;
}
