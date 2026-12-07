#pragma once

#include "Camera/viewpoint.hpp"
#include "Objects/objects.hpp"
#include "track.hpp"
#include <vector>

struct ObjectTrack {
  ObjectId object;
  Track<Viewpoint> path;
};

struct ObjectPose {
  ObjectId object;
  Viewpoint pose;
};

struct Cutscene {
  float duration;
  // ==== keyframes ==== //
  Track<Viewpoint> camera;
  std::vector<ObjectTrack> objects;
};
