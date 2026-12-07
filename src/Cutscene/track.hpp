#pragma once

#include "Camera/viewpoint.hpp"
#include <cassert>
#include <cstddef>
#include <raylib.h>
#include <vector>

template <typename T>
struct Keyframe {
  float time;
  T value;
};

Vector3 blend(const Vector3 &a, const Vector3 &b, float u);
Quaternion blend(const Quaternion &a, const Quaternion &b, float u);
Viewpoint blend(const Viewpoint &a, const Viewpoint &b, float u);

template <typename T>
class Track {
public:
  void add(float time, const T &value);
  T sample(float t) const;

  bool empty() const { return keys.empty(); }
  float end() const;

private:
  std::vector<Keyframe<T>> keys;
};

template <typename T>
void Track<T>::add(float time, const T &value) {
  assert(keys.empty() || time > keys.back().time);
  keys.push_back({time, value});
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

  float u = (t - a.time) / (b.time - a.time);

  return blend(a.value, b.value, u);
}
