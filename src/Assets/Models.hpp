#pragma once
#include <raylib.h>

// ==== free functions ==== //
Model loadModelWithShader(const char* path, Shader shader);
void unloadModelAndTextures(Model &model);
