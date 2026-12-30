#include "Cutscene/cameraShake.hpp"
#include <cmath>
#include <iostream>
#include <raylib.h>
#include <raymath.h>
#include <string>

static int failedTests{0};

static void test(bool condition, const std::string &name) {
  if (!condition) {
    failedTests++;
    std::cerr << "FAILURE: " << name << "\n";
  } else {
    std::cerr << "SUCCEED: " << name << "\n";
  }
}

// exact, so a finished shake can't leave the camera tilted
static bool isStill(Quaternion q) {
  return q.x == 0 && q.y == 0 && q.z == 0 && q.w == 1;
}

// the largest angle on each axis between two times, in degrees
static Vector3 largestAngles(const CameraShake &shake, float from, float to) {
  Vector3 largest{0, 0, 0};
  for (float t = from; t <= to; t += 0.001f) {
    Vector3 angles = QuaternionToEuler(shakeRotation(shake, t));
    largest.x      = fmaxf(largest.x, fabsf(angles.x) * RAD2DEG);
    largest.y      = fmaxf(largest.y, fabsf(angles.y) * RAD2DEG);
    largest.z      = fmaxf(largest.z, fabsf(angles.z) * RAD2DEG);
  }
  return largest;
}

static float largestOf(Vector3 v) { return fmaxf(v.x, fmaxf(v.y, v.z)); }

int main() {
  const CameraShake shake{.time = 2, .duration = 1, .strength = 3};

  test(isStill(shakeRotation(shake, 1.7f)), "Still before the shake");
  test(isStill(shakeRotation(shake, 2)), "Starts from still");
  test(isStill(shakeRotation(shake, 3)), "Still at the end");
  test(isStill(shakeRotation(shake, 3.3f)), "Still after the shake");

  Vector3 early = largestAngles(shake, 2.0f, 2.5f);
  float late    = largestOf(largestAngles(shake, 2.5f, 3.0f));

  test(early.x > shake.strength * 0.5f, "Pitch shakes hard near the start");
  test(early.y > shake.strength * 0.5f, "Yaw shakes hard near the start");
  test(early.z > shake.strength * 0.5f, "Roll shakes hard near the start");
  test(largestOf(early) <= shake.strength + 0.01f, "Never more than its strength");
  // half way through, (1 - progress)^2 leaves a quarter
  test(late > 0 && late <= shake.strength * 0.25f + 0.01f, "Fades out");

  if (failedTests > 0) {
    std::cout << "Total failed: " << failedTests << "\n";
    return 1;
  }
  std::cout << "SUCCESS\n";
  return 0;
}
