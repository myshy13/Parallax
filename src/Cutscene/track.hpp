#pragma once

#include "Camera/viewpoint.hpp"
#include <cassert>
#include <cstddef>
#include <raylib.h>
#include <vector>

// Smooth eases through the key; Sharp lets the position change speed at once
enum class KeyShape { Smooth, Sharp };

template <typename T>
struct Keyframe {
  float time;
  T value;
  KeyShape shape;
};

// seconds before, across and after a segment; zero means there is no key there
struct Spans {
  float before, across, after;
  bool sharpStart{false};
  bool sharpEnd{false};
};

// the value u of the way from a to b, keeping its speed through smooth keys
Vector3 blend(const Vector3 &before, const Vector3 &a, const Vector3 &b,
              const Vector3 &after, const Spans &spans, float u);
Quaternion blend(const Quaternion &before, const Quaternion &a,
                 const Quaternion &b, const Quaternion &after,
                 const Spans &spans, float u);
Viewpoint blend(const Viewpoint &before, const Viewpoint &a, const Viewpoint &b,
                const Viewpoint &after, const Spans &spans, float u);

template <typename T>
class Track {
public:
  void add(float time, const T &value, KeyShape shape = KeyShape::Smooth);
  T sample(float t) const;

  bool empty() const { return keys.empty(); }
  float end() const;

private:
  std::vector<Keyframe<T>> keys;
};

template <typename T>
void Track<T>::add(float time, const T &value, KeyShape shape) {
  assert(keys.empty() || time > keys.back().time);
  keys.push_back({time, value, shape});
}

template <typename T>
float Track<T>::end() const {
  if (keys.empty()) return 0.f;
  return keys.back().time;
}

template <typename T>
T Track<T>::sample(float t) const {
  assert(!keys.empty());
  if (t <= keys.front().time) return keys.front().value;
  if (t >= keys.back().time) return keys.back().value;

  // t is before the last key's time, so this stops before running off the end
  std::size_t i = 1;
  while (t >= keys[i].time) i++;

  const Keyframe<T> &a = keys[i - 1];
  const Keyframe<T> &b = keys[i];
  // at either end of the track the neighbour is the end key itself
  const Keyframe<T> &before = i >= 2 ? keys[i - 2] : a;
  const Keyframe<T> &after  = i + 1 < keys.size() ? keys[i + 1] : b;

  Spans spans{a.time - before.time, b.time - a.time, after.time - b.time,
              a.shape == KeyShape::Sharp, b.shape == KeyShape::Sharp};
  float u = (t - a.time) / spans.across;

  return blend(before.value, a.value, b.value, after.value, spans, u);
}
