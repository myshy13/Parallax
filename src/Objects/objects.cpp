#include "objects.hpp"

#include "Assets/Models.hpp"
#include "Camera/viewpoint.hpp"
#include "ObjectConfigs/ship.hpp"
#include "Renderer/renderer.hpp"
#include <cstddef>
#include <iterator>
#include <optional>
#include <raylib.h>
#include <raymath.h>
#include <span>

struct ObjectSpec {
  const char *path;
  Vector3 scale;
  std::span<const BoundingBox> bounds;
};

static constexpr ObjectSpec SPECS[] = {
    {"assets/models/ship.glb", {1, 1, 1}, SHIP_BOUNDS},     // Ship
    {"assets/models/parachute.glb", {1, 1, 1}, {}},         // Parachute
    {"assets/models/parachute_ground.glb", {1, 1, 1}, {}},  // ParachuteGround
};

static_assert(std::size(SPECS) == static_cast<std::size_t>(ObjectId::Count));

// Scale, then rotate, then move, so the scale never skews or shifts the object.
Matrix poseMatrix(Vector3 scale, const Viewpoint &pose) {
  Matrix scaleM    = MatrixScale(scale.x, scale.y, scale.z);
  Matrix rotationM = QuaternionToMatrix(pose.rotation);
  Matrix positionM =
      MatrixTranslate(pose.position.x, pose.position.y, pose.position.z);

  return scaleM * rotationM * positionM;
}

Objects::Objects(Shader shader) {
  int count = static_cast<int>(std::size(SPECS));
  for (int i = 0; i < count; i++) {
    const ObjectSpec &spec = SPECS[i];

    objects[i].model = loadModelWithShader(spec.path, shader);
    objects[i].scale = spec.scale;
  }
}

Objects::~Objects() {
  for (SceneObject &o : objects) {
    unloadModelAndTextures(o.model);
  }
}

void Objects::setPose(ObjectId id, const Viewpoint &pose) {
  objects[static_cast<size_t>(id)].driven = pose;
}

void Objects::setRest(ObjectId id, const Viewpoint &pose) {
  objects[static_cast<size_t>(id)].rest = pose;
}

Vector3 Objects::getScale(ObjectId id) const {
  return objects[static_cast<size_t>(id)].scale;
}

std::span<const BoundingBox> Objects::getBounds(ObjectId id) {
  return SPECS[static_cast<size_t>(id)].bounds;
}

void Objects::resetPoses() {
  for (SceneObject &o : objects) {
    o.driven.reset();
  }
}

void Objects::draw(Renderer &renderer) const {
  for (const SceneObject &o : objects) {
    std::optional<Viewpoint> pose = o.driven ? o.driven : o.rest;
    if (!pose.has_value()) continue;
    Matrix mat = poseMatrix(o.scale, pose.value());
    for (int i = 0; i < o.model.meshCount; i++) {
      renderer.submit(DrawCommand{&o.model.meshes[i],
                                  &o.model.materials[o.model.meshMaterial[i]],
                                  mat});
    }
  }
}
