#include "objects.hpp"
#include "Camera/viewpoint.hpp"
#include "Renderer/renderer.hpp"
#include <cstddef>
#include <iterator>
#include <optional>
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

struct ObjectSpec {
  const char *path;
  Vector3 scale;
};

static constexpr ObjectSpec SPECS[] = {
    {"assets/models/ship.glb", {0.8f, 1.f, 0.8f}},      // Ship
    {"assets/models/parachute.glb", {1, 1, 1}},         // Parachute
    {"assets/models/parachute_ground.glb", {1, 1, 1}},  // ParachuteGround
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
    Model model            = LoadModel(spec.path);

    for (int m = 0; m < model.materialCount; m++) {
      model.materials[m].shader = shader;
    }

    objects[i].model = model;
    objects[i].scale = spec.scale;
  }
}

Objects::~Objects() {
  for (SceneObject &o : objects) {
    for (int i = 0; i < o.model.materialCount; i++) {
      if (o.model.materials[i].maps[MATERIAL_MAP_ALBEDO].texture.id ==
          rlGetTextureIdDefault())
        continue;
      UnloadTexture(o.model.materials[i].maps[MATERIAL_MAP_ALBEDO].texture);
    }
    UnloadModel(o.model);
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
