#include "Cutscene/track.hpp"
#include "Camera/viewpoint.hpp"
#include <raymath.h>

Vector3 blend(const Vector3 &a, const Vector3 &b, float u) {
  return Vector3Lerp(a, b, u);
}

Quaternion blend(const Quaternion &a, const Quaternion &b, float u) {
  return QuaternionSlerp(a, b, u);
}

Viewpoint blend(const Viewpoint &a, const Viewpoint &b, float u) {
  return {blend(a.position, b.position, u), blend(a.rotation, b.rotation, u)};
}
