#pragma once
#include "Debug/frameTimings.hpp"
#include "Lighting/Lighting.hpp"
#include "Sky/sky.hpp"
#include <functional>
#include <raylib.h>
#include <vector>

struct DrawCommand {
  const Mesh *mesh;
  const Material *material;  // shader + uniforms/textures
  Matrix transform;
};

struct Batch {
  const Mesh *mesh;
  const Material *material;
  std::vector<Matrix> transforms;
};

class Renderer {
public:
  Renderer();  // initialises the shader
  ~Renderer();

  // no copy operations
  Renderer(const Renderer &)            = delete;
  Renderer &operator=(const Renderer &) = delete;

  void submit(const DrawCommand &command) { queue.push_back(command); }
  // Draws everything in the queue; fills batching, sky, meshes and drawCalls.
  void flush(
      Camera3D &camera, FrameTimings &timings,
      std::function<void()> drawOverlays = []() {});

  // ==== getters ==== //
  const Shader &getShader() const { return shader; }
  const Shader &getGroundShader() const { return groundShader; }

  const Texture &getRenderTexture() const { return target.texture; };

  Lighting &getLighting() { return lighting; };
  int getSunLight() const { return sunLight; }

  Sky &getSky() { return sky; }

private:
  void setRenderTexture();
  Shader loadShader(const char *name);
  Shader loadInstancedShader(const char *name);
  static constexpr float RENDER_SCALE = GLSL_VERSION == 100 ? 2.0f : 1.5f;
  RenderTexture2D target{};
  std::vector<DrawCommand> queue{};

  // Filled by loadInstancedShader, so it must stay above the shaders.
  std::vector<unsigned int> instancedShaderIds{};

  int sunLight;
  Shader shader;        // lit shader for the ship
  Shader groundShader;  // makes gridlines

  Lighting lighting;
  Sky sky;
};
