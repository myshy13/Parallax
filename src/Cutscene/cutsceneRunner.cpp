#include "cutsceneRunner.hpp"
#include "Camera/viewpoint.hpp"
#include "cutscene.hpp"
#include <optional>
#include <raylib.h>
#include <raymath.h>
#include <utility>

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
  return Viewpoint{{0, 30, 40}, QuaternionFromEuler(-20 * DEG2RAD, 0, 0)};
}
