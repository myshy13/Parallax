#include "cutsceneRunner.hpp"
#include "Camera/viewpoint.hpp"
#include "cutscene.hpp"
#include <optional>
#include <raylib.h>
#include <raymath.h>
#include <utility>
#include <vector>

void CutsceneRunner::start(Cutscene c) {
  finish();  // just in case a cutscene is already playing
  current = std::move(c);
  time    = 0.f;
}

void CutsceneRunner::update(float dt) {
  if (!current.has_value()) return;
  time += dt;
  if (time >= current->duration) {
    finish();
    return;
  }
  // one loop, two jobs: erases and move due placements into afterPoses
  std::erase_if(current->after, [this](const GroundPlacement &placement) {
    if (time >= placement.time) {
      afterPoses.push_back(placement);
      return true;
    }
    return false;
  });
}

void CutsceneRunner::skip() { finish(); }

std::optional<Viewpoint> CutsceneRunner::getViewpoint() const {
  if (!current.has_value()) return std::nullopt;
  return Viewpoint{current.value().camera.sample(time)};
}

std::vector<ObjectPose> CutsceneRunner::getObjectPoses() const {
  std::vector<ObjectPose> result{};
  if (!current.has_value()) return result;
  for (const ObjectTrack &track : current->objects) {
    if (time > track.path.end()) continue;  // back to its rest pose
    result.push_back({track.object, track.path.sample(time)});
  }
  return result;
}

void CutsceneRunner::finish() {
  if (!current.has_value()) return;
  afterPoses.insert(afterPoses.end(), current->after.begin(),
                    current->after.end());
  current.reset();
}
