#pragma once

#include "Camera/viewpoint.hpp"
#include "cutscene.hpp"
#include <optional>
#include <vector>

class CutsceneRunner {
public:
  void start(Cutscene);
  void update(float dt);
  void skip();
  bool active() const { return current.has_value(); }
  std::optional<Viewpoint> getViewpoint() const;
  std::vector<ObjectPose> getObjectPoses() const;

private:
  float time{0.0f};
  std::optional<Cutscene> current;
};
