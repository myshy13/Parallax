#pragma once

#include "Models.hpp"
#include <rlgl.h>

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
  }

  return model;
}
