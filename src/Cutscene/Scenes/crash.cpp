#include "Camera/viewpoint.hpp"
#include "Cutscene/cutscene.hpp"
#include "Cutscene/scenes.hpp"
#include "Items/items.hpp"
#include "Objects/objects.hpp"
#include <functional>
#include <raylib.h>
#include <raymath.h>
#include <utility>

constexpr float BLACKOUT_TIME = 9.0f;

Cutscene crashCutscene(const Viewpoint &eyes) {
  Cutscene cutscene;
  ObjectTrack parachute{ObjectId::Parachute, {}};

  // y is metres above the player's eyes
  std::function<void(float, float, float, float, Color)> key =
      [&](float time, float y, float pitchDeg, float yawDeg, Color tint) {
        Vector3 position = Vector3Add(eyes.position, {0, y, 0});
        cutscene.camera.add(time,
                            Viewpoint{position,
                                      QuaternionFromEuler(pitchDeg * DEG2RAD,
                                                          yawDeg * DEG2RAD, 0),
                                      tint});
        parachute.path.add(time, {position, QuaternionIdentity()});
      };

  key(0.0f, 50.0f, 89.0f, 0.0f, WHITE);
  key(3.0f, 35.0f, -70.0f, 10.0f, WHITE);
  key(6.0f, 20.0f, 0.0f, 20.0f, WHITE);
  key(7.5f, 12.5f, 0.0f, 55.0f, WHITE);
  key(BLACKOUT_TIME, 0.0f, -89.0f, 90.0f, BLACK);

  // ==== waking up ==== //
  Viewpoint wake = eyes;
  wake.tint      = BLACK;
  cutscene.camera.add(10.0f, wake);  // the camera moves while it's black
  cutscene.camera.add(12.0f, eyes);  // ends exactly at the player's view

  cutscene.duration = cutscene.camera.end();

  cutscene.objects.push_back(std::move(parachute));

  cutscene.after.push_back({ObjectId::ParachuteGround,
                            {-5.0f, 0.0f},
                            1.0f,
                            BLACKOUT_TIME});  // x/z, yaw, time
  cutscene.items.push_back({Item{ItemType::Tracker}, BLACKOUT_TIME});

  return cutscene;
}
