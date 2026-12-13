#include "renderer.hpp"
#include "Debug/frameTimings.hpp"
#include "Raylib/shadowMap.hpp"
#include "Sky/sky.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <utility>
#include <vector>

// Loads assets/shaders/glsl<version>/<name>/<name>.vs and .fs.
Shader Renderer::loadShader(const char *name) {
  const char *vsPath =
      TextFormat("assets/shaders/glsl%i/%s/%s.vs", GLSL_VERSION, name, name);
  const char *fsPath =
      TextFormat("assets/shaders/glsl%i/%s/%s.fs", GLSL_VERSION, name, name);
  return LoadShader(vsPath, fsPath);
}

// For shaders that read the transform from the instanceTransform attribute.
Shader Renderer::loadInstancedShader(const char *name) {
  Shader s = loadShader(name);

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
      groundShader(loadShader("ground")),
      sky() {
  setRenderTexture();

  lighting.addShader(shader);
  lighting.addShader(groundShader);

  sunLight = lighting.createLight({3, 5, -4}, BLACK);  // the sun, set by world

  shadowMapTarget =
      LoadShadowmapRenderTexture(SHADOW_MAP_SIZE, SHADOW_MAP_SIZE);
  depthShader = loadShader("depth");

  bakeNoise();
  sky.setNoise(noiseTarget.texture);
  int noiseSlot = NOISE_TEXTURE_SLOT;
  SetShaderValue(groundShader, GetShaderLocation(groundShader, "noiseMap"),
                 &noiseSlot, SHADER_UNIFORM_INT);
}

Renderer::~Renderer() {
  UnloadShader(shader);
  UnloadShader(groundShader);
  UnloadRenderTexture(target);
  UnloadRenderTexture(noiseTarget);
  UnloadShadowmapRenderTexture(shadowMapTarget);
  UnloadShader(depthShader);
}

void Renderer::addToBatches(std::vector<Batch> &batches,
                            const DrawCommand &command) {
  auto it =
      std::find_if(batches.begin(), batches.end(), [&](const Batch &batch) {
        return batch.mesh == command.mesh && batch.material == command.material;
      });

  if (it == batches.end()) {
    batches.push_back({command.mesh, command.material, {command.transform}});
  } else {
    it->transforms.push_back(command.transform);
  }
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
  std::vector<Batch> shadowBatches;

  float far  = rlGetCullDistanceFar();
  float near = rlGetCullDistanceNear();

  float aspect = (float)GetScreenWidth() / (float)GetScreenHeight();
  Matrix view  = GetCameraMatrix(camera);
  Matrix proj =
      (camera.projection == CAMERA_PERSPECTIVE)
          ? MatrixPerspective(
                camera.fovy * DEG2RAD, aspect, near,
                rlGetCullDistanceFar())  // Adjust near/far to match your rlSetClipPlanes
          : MatrixOrtho(-camera.fovy * aspect * 0.5, camera.fovy * aspect * 0.5,
                        -camera.fovy * 0.5, camera.fovy * 0.5, near, far);

  Matrix viewProjection = MatrixMultiply(view, proj);

  // ==== build batches ==== //
  for (const DrawCommand &command : queue) {
    if (!command.mesh || !command.material) continue;

    addToBatches(shadowBatches, command);

    // without vertices on the CPU there is no box to test, so draw it anyway
    const Mesh &mesh = *command.mesh;
    if (mesh.vertices && mesh.vertexCount > 0) {
      // a new entry starts zeroed, so it never matches and gets filled below
      CachedBounds &entry       = boundsCache[command.mesh];
      const Vector3 firstVertex = {mesh.vertices[0], mesh.vertices[1],
                                   mesh.vertices[2]};

      if (entry.vertices != mesh.vertices ||
          entry.vertexCount != mesh.vertexCount ||
          !(entry.firstVertex == firstVertex)) {
        entry.box         = GetMeshBoundingBox(mesh);
        entry.vertices    = mesh.vertices;
        entry.vertexCount = mesh.vertexCount;
        entry.firstVertex = firstVertex;
      }
      entry.frame = frameCount;  // keeps it through the cache removal below

      if (!inView(viewProjection, command.transform, entry.box)) continue;
    }

    addToBatches(batches, command);
  }

  timings.batching  = msSince(start);
  timings.drawCalls = static_cast<int>(batches.size());

  start = GetTime();
  shadowMap(shadowBatches, camera.position);
  lighting.setShadow(lightVP, shadowMapTarget.depth);
  timings.shadows = msSince(start);

  rlActiveTextureSlot(NOISE_TEXTURE_SLOT);
  rlEnableTexture(noiseTarget.texture.id);
  rlActiveTextureSlot(0);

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
  if (!ColorIsEqual(tint, WHITE)) {
    BeginBlendMode(BLEND_MULTIPLIED);
    DrawRectangle(0, 0, target.texture.width, target.texture.height, tint);
    EndBlendMode();
  }
  EndTextureMode();
  lighting.unbindShadow();

  // ==== cache removal ==== //
  std::erase_if(
      boundsCache,
      [this](const std::pair<const Mesh *const, CachedBounds> &entry) {
        return entry.second.frame != frameCount;
      });
  frameCount++;
}

void Renderer::setRenderTexture() {
  int width  = GetScreenWidth() * RENDER_SCALE;
  int height = GetScreenHeight() * RENDER_SCALE;
  target     = LoadRenderTexture(width, height);
  SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
}

// Renders depth from the sun into shadowMapTarget around `centre`, and keeps
// lightVP for the lit shaders. Call it before the main pass: it binds its own
// render target.
void Renderer::shadowMap(const std::vector<Batch> &batches, Vector3 centre) {
  // Covers the ship from anywhere near it; nothing further out casts shadows.
  constexpr float SHADOW_RADIUS_M = 20.0f;
  constexpr float MAP_WIDTH_M     = 2.0f * SHADOW_RADIUS_M;

  // Below the horizon the sun adds no light, so last frame's map is never seen,
  // and the sun camera would be looking up through the ground.
  std::optional<Light> sun = lighting.getLight(sunLight);
  if (!sun || sun->dir.y <= 0.0f) return;
  // No depth texture support: lightVP stays zero, which the shaders read as lit.
  if (shadowMapTarget.id == 0) return;

  // ==== snap the centre to whole texels ==== //
  // Moving the map by a fraction of a texel makes every shadow edge flicker as
  // the player walks, so it slides in whole texels along the sun camera's own
  // axes (the ones BeginMode3D's LookAt builds from sun->dir and +Z).
  // The grid is measured from an anchor near the player, not the world origin:
  // the axes turn slowly with the sun, and measured from far away that turn
  // would swing the grid by whole texels every frame (sandboxNetwork's
  // shadow hopping). The anchor only moves when the player crosses a line of
  // the coarse grid, which shifts edges by under a texel, once.
  constexpr float ANCHOR_GRID_M = 16.0f;
  const Vector3 anchor = {std::floor(centre.x / ANCHOR_GRID_M) * ANCHOR_GRID_M,
                          0.0f,
                          std::floor(centre.z / ANCHOR_GRID_M) * ANCHOR_GRID_M};
  const float texel    = MAP_WIDTH_M / SHADOW_MAP_SIZE;
  const Vector3 right =
      Vector3Normalize(Vector3CrossProduct({0.0f, 0.0f, 1.0f}, sun->dir));
  const Vector3 up     = Vector3CrossProduct(sun->dir, right);
  const Vector3 offset = Vector3Subtract(centre, anchor);
  const float x        = Vector3DotProduct(offset, right);
  const float y        = Vector3DotProduct(offset, up);
  centre               = Vector3Subtract(
      centre, Vector3Add(Vector3Scale(right, x - std::round(x / texel) * texel),
                                       Vector3Scale(up, y - std::round(y / texel) * texel)));

  // Far enough back that the whole radius is in front of the camera. +Z is
  // never parallel to the sun, which always has an X or Y part.
  const float distance = MAP_WIDTH_M;
  Camera3D sunCamera   = {Vector3Add(centre, Vector3Scale(sun->dir, distance)),
                          centre,
                          {0.0f, 0.0f, 1.0f},
                          MAP_WIDTH_M,
                          CAMERA_ORTHOGRAPHIC};

  const double defaultNear = rlGetCullDistanceNear();
  const double defaultFar  = rlGetCullDistanceFar();

  BeginTextureMode(shadowMapTarget);
  ClearBackground(WHITE);  // depth-only target, so this resets depth
  // Planes just around the radius, so the depth bits (16 on some GLES) are
  // spent where the shadows are. Set before BeginMode3D, which reads them.
  rlSetClipPlanes(distance - SHADOW_RADIUS_M, distance + SHADOW_RADIUS_M);
  BeginMode3D(sunCamera);
  lightVP = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());

  for (const Batch &batch : batches) {
    Material depthMaterial = *batch.material;
    depthMaterial.shader   = depthShader;
    const bool hasBox      = boundsCache.contains(batch.mesh);
    for (const Matrix &transform : batch.transforms) {
      if (hasBox && !inView(lightVP, transform, boundsCache.at(batch.mesh).box))
        continue;
      DrawMesh(*batch.mesh, depthMaterial, transform);
    }
  }

  EndMode3D();
  EndTextureMode();
  rlSetClipPlanes(defaultNear, defaultFar);
}

bool Renderer::inView(Matrix viewProjection, const Matrix &transform,
                      BoundingBox box) {
  std::array<Vector3, 8> corners = {{{box.min.x, box.min.y, box.min.z},
                                     {box.max.x, box.min.y, box.min.z},
                                     {box.min.x, box.max.y, box.min.z},
                                     {box.max.x, box.max.y, box.min.z},
                                     {box.min.x, box.min.y, box.max.z},
                                     {box.max.x, box.min.y, box.max.z},
                                     {box.min.x, box.max.y, box.max.z},
                                     {box.max.x, box.max.y, box.max.z}}};

  // if any of these is = to 8, then don't draw (return false)
  int outLeft = 0, outRight = 0, outBottom = 0, outTop = 0, outNear = 0,
      outFar = 0;

  for (const Vector3 &corner : corners) {
    Vector3 worldPos = Vector3Transform(corner, transform);
    Quaternion clip  = QuaternionTransform(
        {worldPos.x, worldPos.y, worldPos.z, 1.0f}, viewProjection);

    // main checks
    if (clip.x < -clip.w) outLeft++;
    if (clip.x > clip.w) outRight++;
    if (clip.y < -clip.w) outBottom++;
    if (clip.y > clip.w) outTop++;
    if (clip.z < -clip.w) outNear++;
    if (clip.z > clip.w) outFar++;
  }

  if (outLeft == 8 || outRight == 8 || outBottom == 8 || outTop == 8 ||
      outNear == 8 || outFar == 8) {
    return false;
  }

  return true;
}

void Renderer::bakeNoise() {
  Shader noiseShader =
      LoadShader(nullptr, TextFormat("assets/shaders/glsl%i/%s/%s.fs",
                                     GLSL_VERSION, "noise", "noise"));
  noiseTarget      = LoadRenderTexture(NOISE_TEXTURE_SIZE, NOISE_TEXTURE_SIZE);
  int sizeLoc      = GetShaderLocation(noiseShader, "noiseSize");
  const float size = NOISE_TEXTURE_SIZE;  // don't send a constexpr
  SetShaderValue(noiseShader, sizeLoc, &size, SHADER_UNIFORM_FLOAT);
  BeginTextureMode(noiseTarget);
  BeginShaderMode(noiseShader);
  DrawRectangle(0, 0, noiseTarget.texture.width, noiseTarget.texture.height,
                WHITE);  // draw the noise
  EndShaderMode();
  EndTextureMode();

  UnloadShader(noiseShader);
  SetTextureWrap(noiseTarget.texture, TEXTURE_WRAP_REPEAT);
  GenTextureMipmaps(&noiseTarget.texture);
  SetTextureFilter(noiseTarget.texture, TEXTURE_FILTER_TRILINEAR);
}
