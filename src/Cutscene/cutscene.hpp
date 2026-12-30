#pragma once

#include "Camera/viewpoint.hpp"
#include "Items/items.hpp"
#include "Objects/objects.hpp"
#include "cameraShake.hpp"
#include "track.hpp"

#include <raylib.h>
#include <vector>

struct ObjectTrack {
  ObjectId object;
  Track<Viewpoint> path;
};

struct ObjectPose {
  ObjectId object;
  Viewpoint pose;
};

struct GroundPlacement {
  ObjectId object;
  Vector2 position;
  float yaw;
  float time;
};

struct ItemHandout {
  Item item;
  float time;
};

struct Cutscene {
  float duration;
  // ==== keyframes ==== //
  Track<Viewpoint> camera;
  std::vector<ObjectTrack> objects;
  std::vector<GroundPlacement> after;
  std::vector<ItemHandout> items;
  std::vector<CameraShake> shakes;
};
