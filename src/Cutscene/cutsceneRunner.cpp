#include "cutsceneRunner.hpp"
#include "Camera/viewpoint.hpp"
#include "cutscene.hpp"
#include <optional>
#include <raylib.h>
#include <raymath.h>
#include <utility>
#include <vector>

void CutsceneRunner::start(Cutscene c) {
  current = std::move(c);
  time    = 0.f;
}

void CutsceneRunner::update(float dt) {
  if (!current.has_value()) return;
  time += dt;
  if (time >= current->duration) {
    current.reset();
  }
}

void CutsceneRunner::skip() { current.reset(); }

std::optional<Viewpoint> CutsceneRunner::getViewpoint() const {
  if (!current.has_value()) return std::nullopt;
  return Viewpoint{current.value().camera.sample(time)};
}

std::vector<ObjectPose> CutsceneRunner::getObjectPoses() const {
  std::vector<ObjectPose> result{};
  if (!current.has_value()) return result;
  for (const ObjectTrack &track : current->objects) {
    result.push_back({track.object, track.path.sample(time)});
  }
  return result;
}
