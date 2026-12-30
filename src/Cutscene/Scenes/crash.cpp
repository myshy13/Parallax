#include "Camera/viewpoint.hpp"
#include "Cutscene/cameraShake.hpp"
#include "Cutscene/cutscene.hpp"
#include "Cutscene/scenes.hpp"
#include "Cutscene/track.hpp"
#include "Items/items.hpp"
#include "Objects/objects.hpp"
#include <cmath>
#include <functional>
#include <raylib.h>
#include <raymath.h>
#include <utility>

constexpr float LANDING_TIME  = 8.5f;
constexpr float BLACKOUT_TIME = 9.4f;

// ==== ship ==== //
constexpr float DIVE_TIME   = 4.5f;
constexpr float IMPACT_TIME = 6.0f;  // before the fade to black starts at 8.5 s
// metres back along the flight line from the wreck, and up from it
constexpr float SHIP_START_BACK_M = 450.0f;
constexpr float SHIP_START_UP_M   = 160.0f;
constexpr float SHIP_DIVE_BACK_M  = 90.0f;
constexpr float SHIP_DIVE_UP_M    = 30.0f;

constexpr float IMPACT_SHAKE_ANGLE    = 1.3f;
constexpr float IMPACT_SHAKE_DURATION = 2.1f;

constexpr float LANDING_SHAKE_ANGLE    = 1.5f;
constexpr float LANDING_SHAKE_DURATION = .5f;

// ==== fall ==== //
// metres above the player's eyes
constexpr float MAX_HEIGHT     = 50.0f;
constexpr float LANDING_HEIGHT = 1.0f;

constexpr float DOWN_PITCH = -89.0f;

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

  // falls at one speed until LANDING_TIME, then stays at LANDING_HEIGHT
  std::function<void(float, float, float, Color)> key =
      [&](float time, float pitchDeg, float yawDeg, Color tint) {
        float left       = fmaxf(1.0f - time / LANDING_TIME, 0.0f);
        float height     = Lerp(LANDING_HEIGHT, MAX_HEIGHT, left);
        Vector3 position = Vector3Add(eyes.position, {0, height, 0});
        cutscene.camera.add(
            time,
            Viewpoint{position,
                      QuaternionFromEuler(pitchDeg * DEG2RAD,
                                          yawDeg * DEG2RAD + yawToWreck, 0),
                      tint},
            KeyShape::Sharp);
        parachute.path.add(time,
                           {position, QuaternionFromEuler(0, yawToWreck, 0)},
                           KeyShape::Sharp);
      };

  key(0.0f, 0.0f, 20.0f, WHITE);
  key(3.0f, 76.0f, 5.0f, WHITE);
  key(4.0f, 30.0f, 5.0f, WHITE);
  key(5.5f, 2.0f, 1.0f, WHITE);
  key(7.5f, -5.0f, 0.0f, WHITE);
  key(LANDING_TIME, DOWN_PITCH, 0.0f, WHITE);
  key(BLACKOUT_TIME, DOWN_PITCH, 0.0f, BLACK);

  // ==== ship ==== //
  // nose along the path to the next key; the last key is the wreck itself
  ship.path.add(0.0f,
                Viewpoint{start, shipFacing(Vector3Normalize(dive - start))});
  ship.path.add(
      DIVE_TIME,
      Viewpoint{dive, shipFacing(Vector3Normalize(wreck.position - dive))});
  ship.path.add(IMPACT_TIME, wreck);

  cutscene.shakes.push_back(
      CameraShake{IMPACT_TIME, IMPACT_SHAKE_DURATION, IMPACT_SHAKE_ANGLE});
  cutscene.shakes.push_back(
      CameraShake{LANDING_TIME, LANDING_SHAKE_DURATION, LANDING_SHAKE_ANGLE});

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
