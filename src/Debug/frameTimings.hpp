#pragma once

#include <raylib.h>

// Milliseconds of CPU time per part of a frame; GPU work shows up in present.
struct FrameTimings {
  float update{};
  float submit{};
  float batching{};
  float sky{};
  float meshes{};
  float present{};
  float shadows{};
  int drawCalls{};
};

// Milliseconds since a GetTime() reading; double, as GetTime() counts from start.
inline float msSince(double start) {
  return static_cast<float>((GetTime() - start) * 1000.0);
}
