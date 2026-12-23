#include "Camera/viewpoint.hpp"
#include "Cutscene/cameraShake.hpp"
#include "Cutscene/cutscene.hpp"
#include "Cutscene/scenes.hpp"
#include "Items/items.hpp"
#include "Objects/objects.hpp"
#include <cmath>
#include <functional>
#include <raylib.h>
#include <raymath.h>
#include <utility>

constexpr float BLACKOUT_TIME = 9.0f;

// ==== ship ==== //
constexpr float DIVE_TIME   = 4.5f;
constexpr float IMPACT_TIME = 6.0f;  // before the fade to black starts at 7.5 s
// metres back along the flight line from the wreck, and up from it
constexpr float SHIP_START_BACK_M = 450.0f;
constexpr float SHIP_START_UP_M   = 160.0f;
constexpr float SHIP_DIVE_BACK_M  = 90.0f;
constexpr float SHIP_DIVE_UP_M    = 30.0f;

constexpr float SHAKE_ANGLE    = 1.3f;
constexpr float SHAKE_DURATION = 2.1f;

// upright ship, nose (+X) along a unit dir: pitch first, then yaw like the wreck
static Quaternion shipFacing(Vector3 dir) {
  Quaternion pitch = QuaternionFromAxisAngle({0.0f, 0.0f, 1.0f}, asinf(dir.y));
  Quaternion yaw =
      QuaternionFromAxisAngle({0.0f, 1.0f, 0.0f}, -atan2f(dir.z, dir.x));
  return QuaternionMultiply(yaw, pitch);
}

Cutscene crashCutscene(const Viewpoint &eyes, const Viewpoint &wreck) {
  Cutscene cutscene;
  ObjectTrack parachute{ObjectId::Parachute, {}};
  ObjectTrack ship{ObjectId::Ship, {}};

  // flat direction of flight: over the player, then on to the wreck
  const Vector3 flight =
      Vector3Normalize({wreck.position.x - eyes.position.x, 0.0f,
                        wreck.position.z - eyes.position.z});
  const Vector3 start = wreck.position - flight * SHIP_START_BACK_M +
                        Vector3{0.0f, SHIP_START_UP_M, 0.0f};
  const Vector3 dive  = wreck.position - flight * SHIP_DIVE_BACK_M +
                        Vector3{0.0f, SHIP_DIVE_UP_M, 0.0f};

  const float yawToWreck = atan2f(-flight.x, -flight.z);

  // y is metres above the player's eyes
  std::function<void(float, float, float, float, Color)> key =
      [&](float time, float y, float pitchDeg, float yawDeg, Color tint) {
        Vector3 position = Vector3Add(eyes.position, {0, y, 0});
        cutscene.camera.add(
            time,
            Viewpoint{position,
                      QuaternionFromEuler(pitchDeg * DEG2RAD,
                                          yawDeg * DEG2RAD + yawToWreck, 0),
                      tint});
        parachute.path.add(time,
                           {position, QuaternionFromEuler(0, yawToWreck, 0)});
      };

  key(0.0f, 50.0f, 0.0f, 20.0f, WHITE);
  key(3.0f, 35.0f, 76.0f, 5.0f, WHITE);
  key(4.0f, 30.0f, 30.0f, 5.0f, WHITE);
  key(5.5f, 22.5f, 2.0f, 1.0f, WHITE);
  key(7.5f, 12.5f, -5.0f, 0.0f, WHITE);
  key(BLACKOUT_TIME, 0.0f, -89.0f, 0.0f, BLACK);

  // ==== ship ==== //
  // nose along the path to the next key; the last key is the wreck itself
  ship.path.add(0.0f,
                Viewpoint{start, shipFacing(Vector3Normalize(dive - start))});
  ship.path.add(
      DIVE_TIME,
      Viewpoint{dive, shipFacing(Vector3Normalize(wreck.position - dive))});
  ship.path.add(IMPACT_TIME, wreck);

  cutscene.shakes.push_back({IMPACT_TIME, SHAKE_DURATION, SHAKE_ANGLE});

  // ==== waking up ==== //
  Viewpoint wake = eyes;
  wake.tint      = BLACK;
  cutscene.camera.add(10.0f, wake);  // the camera moves while it's black
  cutscene.camera.add(12.0f, eyes);  // ends exactly at the player's view

  cutscene.duration = cutscene.camera.end();

  cutscene.objects.push_back(std::move(parachute));
  cutscene.objects.push_back(std::move(ship));

  cutscene.after.push_back({ObjectId::ParachuteGround,
                            {-5.0f, 0.0f},
                            1.0f,
                            BLACKOUT_TIME});  // x/z, yaw, time
  cutscene.items.push_back({Item{ItemType::Tracker}, BLACKOUT_TIME});

  return cutscene;
}
