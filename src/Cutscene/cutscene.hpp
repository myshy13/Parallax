#pragma once

#include "Camera/viewpoint.hpp"
#include <vector>

template <typename T>
struct Keyframe {
  float time;
  T value;
};

struct Cutscene {
  float duration;
  std::vector<Keyframe<Viewpoint>> camera;
};
