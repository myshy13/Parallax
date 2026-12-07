#pragma once

#include "Camera/viewpoint.hpp"
#include "track.hpp"

struct Cutscene {
  float duration;
  Track<Viewpoint> camera;
};
