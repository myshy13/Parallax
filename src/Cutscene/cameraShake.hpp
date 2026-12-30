#pragma once
#include <raylib.h>

struct CameraShake {
  float time;      // seconds into the cutscene
  float duration;  // seconds
  float strength;  // largest angle on each axis, in degrees
};

Quaternion shakeRotation(const CameraShake &shake, float time);
