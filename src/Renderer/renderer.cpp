#include "renderer.hpp"
#include "Debug/frameTimings.hpp"
#include "Sky/sky.hpp"
#include <algorithm>
#include <raylib.h>
#include <raymath.h>
#include <vector>

Shader Renderer::loadInstancedShader(const char *name) {
  const char *vsPath =
      TextFormat("assets/shaders/glsl%i/%s/%s.vs", GLSL_VERSION, name, name);
  const char *fsPath =
      TextFormat("assets/shaders/glsl%i/%s/%s.fs", GLSL_VERSION, name, name);
  Shader s = ::LoadShader(vsPath, fsPath);

  s.locs[SHADER_LOC_MATRIX_MODEL] =
      GetShaderLocationAttrib(s, "instanceTransform");
  if (s.locs[SHADER_LOC_MATRIX_MODEL] == -1) {
    TraceLog(LOG_ERROR, "Shader %s location = -1", name);
  }
  instancedShaderIds.push_back(s.id);
  return s;
}

static_assert(GLSL_VERSION == 330 || GLSL_VERSION == 100,
              "Invalid glsl version");
Renderer::Renderer()
    : shader(loadInstancedShader("shader")),
      groundShader(LoadShader(TextFormat("assets/shaders/glsl%i/%s/%s.vs",
                                         GLSL_VERSION, "ground", "ground"),
                              TextFormat("assets/shaders/glsl%i/%s/%s.fs",
                                         GLSL_VERSION, "ground", "ground"))),
      sky() {
  setRenderTexture();

  lighting.addShader(shader);
  lighting.addShader(groundShader);

  sunLight = lighting.createLight({3, 5, -4}, BLACK);  // the sun, set by world
}

Renderer::~Renderer() {
  UnloadShader(shader);
  UnloadShader(groundShader);
  UnloadRenderTexture(target);
}

void Renderer::flush(Camera3D &camera, FrameTimings &timings,
                     std::function<void()> drawOverlays) {
  if (IsWindowResized() && GetScreenHeight() > 0 && GetScreenWidth() > 0) {
    UnloadRenderTexture(target);
    setRenderTexture();
  }
  // ==== draw ==== //
  double start = GetTime();
  std::vector<Batch> batches;

  // ==== build batches ==== //
  for (const DrawCommand &command : queue) {
    if (!command.mesh || !command.material) continue;

    // check it doesn't already exist yet
    auto it =
        std::find_if(batches.begin(), batches.end(), [&](const Batch &batch) {
          return batch.mesh == command.mesh &&
                 batch.material == command.material;
        });

    if (it == batches.end()) {
      batches.push_back({command.mesh, command.material, {command.transform}});
    } else {
      it->transforms.push_back(command.transform);
    }
  }

  timings.batching  = msSince(start);
  timings.drawCalls = static_cast<int>(batches.size());

  BeginTextureMode(target);
  ClearBackground(BLACK);
  BeginMode3D(camera);
  start = GetTime();
  sky.draw(camera.position);
  timings.sky = msSince(start);
  lighting.upload(camera.position);
  // ==== render batches ==== //
  start = GetTime();
  for (const Batch &batch : batches) {
    bool instanced =
        std::find(instancedShaderIds.begin(), instancedShaderIds.end(),
                  batch.material->shader.id) != instancedShaderIds.end();
    if (instanced) {
      DrawMeshInstanced(*batch.mesh, *batch.material, batch.transforms.data(),
                        static_cast<int>(batch.transforms.size()));
    } else {
      for (const Matrix &transform : batch.transforms) {
        DrawMesh(*batch.mesh, *batch.material, transform);
      }
    }
  }
  timings.meshes = msSince(start);

  drawOverlays();
  queue.clear();
  EndMode3D();
  EndTextureMode();
}

void Renderer::setRenderTexture() {
  int width  = GetScreenWidth() * RENDER_SCALE;
  int height = GetScreenHeight() * RENDER_SCALE;
  target     = LoadRenderTexture(width, height);
  SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
}
