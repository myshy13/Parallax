#pragma once

#include "Models.hpp"
#include "Lighting/light.hpp"
#include <cmath>
#include <raylib.h>
#include <rlgl.h>

// A .glb stores base colours in linear light, but the shaders expect sRGB.
static unsigned char linearToSrgb(unsigned char channel) {
  const float linear = channel / COLOUR_CHANNEL_MAX;
  return static_cast<unsigned char>(
      std::round(std::pow(linear, 1.0f / GAMMA) * COLOUR_CHANNEL_MAX));
}

void unloadModelAndTextures(Model& model) {
  for (int i = 0; i < model.materialCount; i++) {
    if (model.materials[i].maps[MATERIAL_MAP_ALBEDO].texture.id ==
        rlGetTextureIdDefault())
      continue;
    UnloadTexture(model.materials[i].maps[MATERIAL_MAP_ALBEDO].texture);
  }
  UnloadModel(model);
}

Model loadModelWithShader(const char *path, Shader shader) {
  Model model = LoadModel(path);

  for (int m = 0; m < model.materialCount; m++) {
    model.materials[m].shader = shader;

    // the colour only: the texture is already sRGB, and alpha is never encoded
    Color &colour = model.materials[m].maps[MATERIAL_MAP_ALBEDO].color;
    colour.r      = linearToSrgb(colour.r);
    colour.g      = linearToSrgb(colour.g);
    colour.b      = linearToSrgb(colour.b);
  }

  return model;
}
