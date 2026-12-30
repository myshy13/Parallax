#include "cameraShake.hpp"

#include <cmath>
#include <raylib.h>
#include <raymath.h>

// wobbles per second, in radians per second for sinf
constexpr float TURN       = 2.0f * PI;
constexpr float PITCH_FREQ = 7.0f * TURN;
constexpr float YAW_FREQ   = 9.0f * TURN;
constexpr float ROLL_FREQ  = 11.0f * TURN;

Quaternion shakeRotation(const CameraShake &shake, float time) {
  float elapsed = time - shake.time;
  if (elapsed < 0 || elapsed >= shake.duration) return QuaternionIdentity();
  float remaining = 1.0f - elapsed / shake.duration;
  float amount    = shake.strength * remaining * remaining * DEG2RAD;

  return QuaternionFromEuler(amount * sinf(elapsed * PITCH_FREQ),
                             amount * sinf(elapsed * YAW_FREQ),
                             amount * sinf(elapsed * ROLL_FREQ));
}
