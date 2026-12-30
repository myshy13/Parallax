#include "cutsceneRunner.hpp"
#include "Camera/viewpoint.hpp"
#include "cameraShake.hpp"
#include "cutscene.hpp"
#include <cassert>
#include <optional>
#include <raylib.h>
#include <raymath.h>
#include <utility>
#include <vector>

void CutsceneRunner::start(Cutscene c) {
  // a track with no keys has nothing to sample
  assert(!c.camera.empty());
  for ([[maybe_unused]] const ObjectTrack &track : c.objects)
    assert(!track.path.empty());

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
  // one loop, two jobs: erase due placements and move them into afterPoses
  std::erase_if(current->after, [this](const GroundPlacement &placement) {
    if (time >= placement.time) {
      afterPoses.push_back(placement);
      return true;
    }
    return false;
  });

  // one loop, two jobs: erase due items and move them into dueItems
  std::erase_if(current->items, [this](const ItemHandout &item) {
    if (time >= item.time) {
      dueItems.push_back(item);
      return true;
    }
    return false;
  });
}

void CutsceneRunner::skip() { finish(); }

std::optional<Viewpoint> CutsceneRunner::getViewpoint() const {
  if (!current.has_value()) return std::nullopt;
  Viewpoint view = Viewpoint{current.value().camera.sample(time)};
  for (const CameraShake &shake : current->shakes)
    view.rotation =
        QuaternionMultiply(view.rotation, shakeRotation(shake, time));
  return view;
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
  dueItems.insert(dueItems.end(), current->items.begin(), current->items.end());
  current.reset();
}
