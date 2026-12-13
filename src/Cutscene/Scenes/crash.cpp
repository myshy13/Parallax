#include "Camera/viewpoint.hpp"
#include "Cutscene/cutscene.hpp"
#include "Cutscene/scenes.hpp"
#include "Objects/objects.hpp"
#include <functional>
#include <raylib.h>
#include <raymath.h>
#include <utility>

Cutscene crashCutscene() {
  Cutscene cutscene;
  cutscene.duration = 9.0f;
  ObjectTrack parachute{ObjectId::Parachute, {}};

  std::function<void(float, float, float, float, Color)> key =
      [&](float time, float y, float pitchDeg, float yawDeg, Color tint) {
        cutscene.camera.add(time,
                            Viewpoint{{0, y, 0},
                                      QuaternionFromEuler(pitchDeg * DEG2RAD,
                                                          yawDeg * DEG2RAD, 0),
                                      tint});
        parachute.path.add(time, {{0, y, 0}, QuaternionIdentity()});
      };

  key(0.0f, 50.0f, 89.0f, 0.0f, WHITE);
  key(3.0f, 35.0f, -70.0f, 10.0f, WHITE);
  key(6.0f, 20.0f, 0.0f, 20.0f, WHITE);
  key(7.5f, 12.5f, 0.0f, 55.0f, WHITE);
  key(9.0f, 5.0f, -89.0f, 90.0f, BLACK);

  cutscene.objects.push_back(std::move(parachute));

  cutscene.after.push_back(
      {ObjectId::ParachuteGround, {-5.0f, 0.0f}, 1.0f});  // x/z, yaw

  return cutscene;
}
