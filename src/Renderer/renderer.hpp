#pragma once
#include "Debug/frameTimings.hpp"
#include "Lighting/Lighting.hpp"
#include "Sky/sky.hpp"
#include <functional>
#include <raylib.h>
#include <unordered_map>
#include <vector>

struct DrawCommand {
  const Mesh *mesh;
  const Material *material;  // shader + uniforms/textures
  Matrix transform;
  bool castsShadow = true;
};

struct Batch {
  const Mesh *mesh;
  const Material *material;
  std::vector<Matrix> transforms;
};

struct CachedBounds {
  BoundingBox box;
  const float *vertices;  // mesh.vertices when the box was computed
  int vertexCount;
  Vector3 firstVertex;  // copy of vertices[0..2]
  unsigned int frame;   // last frame this mesh was submitted
};

class Renderer {
public:
  Renderer();  // initialises the shader
  ~Renderer();

  // no copy operations
  Renderer(const Renderer &)            = delete;
  Renderer &operator=(const Renderer &) = delete;

  void submit(const DrawCommand &command) { queue.push_back(command); }
  // Multiplies the next frame; white leaves it unchanged.
  void setTint(Color colour) { tint = colour; }
  // Draws everything in the queue; fills batching, sky, meshes and drawCalls.
  void flush(
      Camera3D &camera, FrameTimings &timings,
      std::function<void()> drawOverlays = []() {});

  // ==== getters ==== //
  const Shader &getShader() const { return shader; }
  const Shader &getGroundShader() const { return groundShader; }

  const Texture &getRenderTexture() const { return target.texture; }

  Lighting &getLighting() { return lighting; }
  int getSunLight() const { return sunLight; }

  Sky &getSky() { return sky; }

  const Texture2D &getShadowDepth() const { return shadowMapTarget.depth; }

private:
  // ==== constants ==== //
  static constexpr int SHADOW_MAP_SIZE    = GLSL_VERSION == 100 ? 2048 : 4096;
  static constexpr float RENDER_SCALE     = GLSL_VERSION == 100 ? 1.3f : 1.5f;
  static constexpr int NOISE_TEXTURE_SIZE = 1024;
  static constexpr int NOISE_TEXTURE_SLOT = 6;

  // ==== methods ==== //
  void shadowMap(const std::vector<Batch> &batches, Vector3 centre);
  void setRenderTexture();
  Shader loadShader(const char *name);
  Shader loadInstancedShader(const char *name);

  // ==== helpers ==== //
  void addToBatches(std::vector<Batch> &batches, const DrawCommand &command);
  bool inView(Matrix viewProjection, const Matrix &transform, BoundingBox box);
  void bakeNoise();

  // ==== rendering ==== //
  RenderTexture2D target{};
  RenderTexture2D noiseTarget{};
  std::vector<DrawCommand> queue{};
  Color tint{WHITE};

  // ==== shadow map ==== //
  RenderTexture2D shadowMapTarget{};
  Shader depthShader{};
  Matrix lightVP{};

  // ==== shaders ==== //
  // Filled by loadInstancedShader, so it must stay above the shaders.
  std::vector<unsigned int> instancedShaderIds{};
  int sunLight;
  Shader shader;        // lit shader for the ship
  Shader groundShader;  // makes gridlines

  // ==== classes ==== //
  Lighting lighting;
  Sky sky;

  // ==== caches ==== //
  std::unordered_map<const Mesh *, CachedBounds> boundsCache;
  unsigned int frameCount = 0;
};
