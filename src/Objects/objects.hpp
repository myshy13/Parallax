#pragma once

#include "Camera/viewpoint.hpp"
#include "Renderer/renderer.hpp"
#include <array>
#include <cstddef>
#include <optional>
#include <raylib.h>
#include <span>
#include <raymath.h>

enum class ObjectId { Ship, Parachute, ParachuteGround, Count };

struct SceneObject {
  Model model;
  Vector3 scale{1, 1, 1};
  std::optional<Viewpoint> rest;
  std::optional<Viewpoint> driven;
};

Matrix poseMatrix(Vector3 scale, const Viewpoint &pose);

class Objects {
public:
  explicit Objects(Shader shader);
  ~Objects();
  Objects(const Objects &)            = delete;
  Objects &operator=(const Objects &) = delete;

  void setRest(ObjectId id, const Viewpoint &pose);
  void setPose(ObjectId id, const Viewpoint &pose);
  void resetPoses();
  void draw(Renderer &renderer) const;

  Vector3 getScale(ObjectId id) const;
  static std::span<const BoundingBox> getBounds(ObjectId id);


private:
  std::array<SceneObject, static_cast<size_t>(ObjectId::Count)> objects;
};