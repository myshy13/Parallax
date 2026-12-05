#pragma once

#include <cmath>
#include <raylib.h>

constexpr float COLOUR_CHANNEL_MAX = 255.0f;
// sRGB is close to linear light raised to 1 / 2.2; the shaders use the same
constexpr float GAMMA = 2.2f;

// converts a colour to a shader-usable rgb vector (alpha is ignored)
inline Vector3 colourToVector(Color colour) {
  return {colour.r / COLOUR_CHANNEL_MAX, colour.g / COLOUR_CHANNEL_MAX,
          colour.b / COLOUR_CHANNEL_MAX};
}

// Like colourToVector, but in linear light for the lighting maths. The sky
// does no lighting, so it keeps colourToVector.
inline Vector3 colourToLinear(Color colour) {
  Vector3 out = colourToVector(colour);
  out.x       = std::pow(out.x, GAMMA);
  out.y       = std::pow(out.y, GAMMA);
  out.z       = std::pow(out.z, GAMMA);
  return out;
}

struct Light {
  int id;
  Vector3 dir;  // unit vector pointing TO the light (surface -> sun)
  Color colour;
};
