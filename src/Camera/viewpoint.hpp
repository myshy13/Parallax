#pragma once

#include <raylib.h>
#include <raymath.h>

constexpr Vector3 FORWARD = {0.0f, 0.0f, -1.0f};
constexpr Vector3 UP      = {0.0f, 1.0f, 0.0f};

struct Viewpoint {
  Vector3 position{0, 0, 0};
  Quaternion rotation{0, 0, 0, 1};
  Color tint{255, 255, 255, 255};  // multiplies the frame; keep alpha at 255

  void applyTo(Camera3D &camera) const {
    camera.position = position;
    camera.up       = Vector3RotateByQuaternion(UP, rotation);
    camera.target =
        Vector3Add(position, Vector3RotateByQuaternion(FORWARD, rotation));
  }
};
