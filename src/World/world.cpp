#include "world.hpp"
#include "Lighting/light.hpp"
#include "Renderer/renderer.hpp"
#include "Terrain/heightPoints.hpp"
#include "Terrain/terrain.hpp"
#include "rlgl.h"
#include "seedHelpers.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <raylib.h>
#include <raymath.h>
#include <unordered_set>
#include <vector>

// ==== ship collider bounds, in the model's own space ==== //
constexpr BoundingBox SHIP_HULL_BOUNDS{{-6.02f, 0.0f, -2.78f},
                                       {6.25f, 3.53f, 2.79f}};
// Thin planks, so each wing is its own box and the space under it stays open.
constexpr BoundingBox SHIP_WING_NEG_Z_BOUNDS{{-0.03f, 2.17f, -8.33f},
                                             {1.97f, 2.37f, -2.33f}};
constexpr BoundingBox SHIP_WING_POS_Z_BOUNDS{{-0.03f, 2.117f, 2.30f},
                                             {2.00f, 2.37f, 8.33f}};

World::World(Renderer &renderer)
    : seed(rand()),
      renderer(renderer),
      lighting(renderer.getLighting()),
      terrain(seed) {
  Mesh groundPlaneMesh =
      GenMeshPlane(GROUND_PLANE_SIZE, GROUND_PLANE_SIZE, 1, 1);
  ground = LoadModelFromMesh(groundPlaneMesh);
  ground.materials[0].maps[MATERIAL_MAP_DIFFUSE].color = WHITE;
  ground.materials[0].shader = renderer.getGroundShader();

  ship = LoadModel("assets/models/ship.glb");
  for (int i = 0; i < ship.materialCount; i++) {
    ship.materials[i].shader = renderer.getShader();
  }

  // Scale, then rotate, then move, so the scale never skews or shifts the ship.
  shipTransform =
      MatrixScale(0.8f, 1.f, 0.8f) *
      MatrixRotateXYZ({5.f * DEG2RAD, 10.f * DEG2RAD, -10.f * DEG2RAD}) *
      MatrixTranslate(12.f, -0.5f, 0.f);

  // ==== colliders ==== //
  // The ground's top face is y = 0, so the box hangs below it.
  Transform groundBox{{0.f, -GROUND_THICKNESS / 2, 0.f},
                      QuaternionIdentity(),
                      {GROUND_PLANE_SIZE, GROUND_THICKNESS, GROUND_PLANE_SIZE}};
  colliders.push_back(GetOBBFromTransform(groundBox, Vector3One()));
  colliders.push_back(GetOBBFromMatrix(shipTransform, SHIP_HULL_BOUNDS));
  colliders.push_back(GetOBBFromMatrix(shipTransform, SHIP_WING_NEG_Z_BOUNDS));
  colliders.push_back(GetOBBFromMatrix(shipTransform, SHIP_WING_POS_Z_BOUNDS));

  Shader shader     = renderer.getGroundShader();
  int seedOffsetLoc = GetShaderLocation(shader, "seedOffset");

  Vector2 seedOffset = hashSeed(seed);
  SetShaderValue(shader, seedOffsetLoc, &seedOffset, SHADER_UNIFORM_VEC2);

  dayLengthSecs = hashDayLength(seed);
  elapsed =
      0.248f *
      dayLengthSecs;  // player first starts in the world just before sunrise

  skyColour = hashSkyColour(seed);

  renderer.getSky().setCloudOrigin(hashCloudOrigin(seed));
}

void World::update(float dt, Vector3 viewerPos) {
  elapsed += dt;
  elapsed         = std::fmod(elapsed, dayLengthSecs);
  dayFactor       = getDayFactor();
  sunDirection    = getSunDirection();
  skyFactor       = getSkyFactor();
  Color tintedSun = getSunColour();

  int sunLight = renderer.getSunLight();
  lighting.setLight(sunLight,
                    Light{sunLight, sunDirection,
                          ColorBrightness(tintedSun, dayFactor - 1.0f)});
  unsigned char ambient =
      255 * std::lerp(AMBIENT_NIGHT_FLOOR, AMBIENT_DAY_CEIL, skyFactor);
  lighting.setAmbient({ambient, ambient, ambient, 255});

  // The sky follows skyFactor (twilight); direct sun on the ground follows
  // dayFactor.
  Color dimmedSkyColour = ColorBrightness(skyColour, skyFactor - 1.0f);
  Color dimmedSunColour = ColorBrightness(tintedSun, skyFactor - 1.0f);
  Color haze            = ColorBrightness(WHITE, skyFactor - 1.0f);
  Color horizonColour   = ColorLerp(dimmedSkyColour, haze, HORIZON_HAZE);
  renderer.getSky().update(dt, dimmedSkyColour, horizonColour, sunDirection,
                           dimmedSunColour);

  // ==== build missing chunk meshes, nearest first ==== //
  std::vector<const Chunk *> missing;
  for (const Chunk *c : terrain.getChunks(viewerPos, VIEW_RADIUS_M)) {
    if (!chunkMeshes.contains(packId(c->cx, c->cz))) missing.push_back(c);
  }

  // squared distance from the viewer to the chunk's centre (X and Z only)
  auto distSq = [&](const Chunk *c) {
    float dx = (c->cx + 0.5f) * CHUNK_SIZE_M - viewerPos.x;
    float dz = (c->cz + 0.5f) * CHUNK_SIZE_M - viewerPos.z;
    return dx * dx + dz * dz;
  };
  std::sort(
      missing.begin(), missing.end(),
      [&](const Chunk *a, const Chunk *b) { return distSq(a) < distSq(b); });

  int builtMeshes = 0;
  for (const Chunk *c : missing) {
    if (builtMeshes >= MESH_BUILD_MAX) break;
    chunkMeshes[packId(c->cx, c->cz)] = buildChunkMesh(*c);
    builtMeshes++;
  }

  // ==== unload meshes well outside the view ==== //
  std::unordered_set<int64_t> keep;
  for (const Chunk *c :
       terrain.getChunks(viewerPos, VIEW_RADIUS_M + UNLOAD_MARGIN_M)) {
    keep.insert(packId(c->cx, c->cz));
  }

  for (auto it = chunkMeshes.begin(); it != chunkMeshes.end();
       /* no increment */) {
    if (keep.contains(it->first)) {
      ++it;
    } else {
      UnloadMesh(it->second);
      it = chunkMeshes.erase(it);
    }
  }
}

Color World::getSunColour() const {
  Vector3 skyColourVector = colourToVector(skyColour);
  Vector3 sunColourVector = colourToVector(SUN_COLOUR);

  // Per-channel extinction: channels the sky is bright in leave the beam.
  Vector3 beta = Vector3Divide(skyColourVector, sunColourVector);

  // Extra air the beam crosses compared with the sun at the zenith.
  float height = Clamp(getSunDirection().y, 0.0f, 1.0f);
  float extraAirmass =
      1.0f / (height + AIRMASS_OFFSET) - 1.0f / (1.0f + AIRMASS_OFFSET);

  Vector3 exponent = Vector3Scale(beta, -SUN_TINT_STRENGTH * extraAirmass);
  Vector3 tint     = {expf(exponent.x), expf(exponent.y), expf(exponent.z)};
  Vector3 tinted   = Vector3Multiply(sunColourVector, tint);

  return ColorFromNormalized({tinted.x, tinted.y, tinted.z, 1.0f});
}

void World::draw() {
  for (auto &[key, mesh] : chunkMeshes)
    renderer.submit(DrawCommand{&mesh, &ground.materials[0], MatrixIdentity()});
  for (int i = 0; i < ship.meshCount; i++) {
    renderer.submit(DrawCommand{
        &ship.meshes[i], &ship.materials[ship.meshMaterial[i]], shipTransform});
  }
}

float World::getDayFactor() const {
  float height = getSunDirection().y;
  float t = Clamp((height - DAY_RAMP_START) / (DAY_RAMP_END - DAY_RAMP_START),
                  0.0f, 1.0f);

  return t * t * (3.0f - 2.0f * t);
}

float World::getSkyFactor() const {
  float height = getSunDirection().y;
  float t =
      Clamp((height - SKY_FACTOR_START) / (SKY_FACTOR_END - SKY_FACTOR_START),
            0.0f, 1.0f);

  return t * t * (3.0f - 2.0f * t);
}

World::~World() {
  for (int i = 0; i < ship.materialCount; i++) {
    if (ship.materials[i].maps[MATERIAL_MAP_ALBEDO].texture.id ==
        rlGetTextureIdDefault())
      continue;
    UnloadTexture(ship.materials[i].maps[MATERIAL_MAP_ALBEDO].texture);
  }

  // unload chunk meshes
  for (auto c : chunkMeshes) UnloadMesh(c.second);

  UnloadModel(ship);
  UnloadModel(ground);
}

constexpr float TAU          = 2.f * PI;
constexpr float SUN_MODIFIER = .2f;

Vector3 World::getSunDirection() const {
  float phase = getDayPhase();
  float angle = (0.5 - phase) * TAU;

  Vector3 vector = {std::sinf(angle), std::cosf(angle), SUN_MODIFIER};
  vector         = Vector3Normalize(vector);

  return vector;
}

Mesh World::buildChunkMesh(const Chunk &chunk) {
  Mesh mesh          = {};
  mesh.vertexCount   = POINTS_PER_SIDE * POINTS_PER_SIDE;    // 289
  mesh.triangleCount = CELLS_PER_SIDE * CELLS_PER_SIDE * 2;  // 512
  mesh.vertices      = (float *)RL_MALLOC(mesh.vertexCount * 3 * sizeof(float));
  mesh.indices       = (unsigned short *)RL_MALLOC(mesh.triangleCount * 3 *
                                                   sizeof(unsigned short));

  // ==== vertices ==== //
  for (int v = 0; v < mesh.vertexCount; v++) {
    Vector3 p                = terrain.getPosition(chunk.heightPoints[v]);
    mesh.vertices[v * 3]     = p.x;  // x
    mesh.vertices[v * 3 + 1] = p.y;  // y
    mesh.vertices[v * 3 + 2] = p.z;  // z
  }

  // ==== indices ==== //
  int t = 0;
  for (int j = 0; j < CELLS_PER_SIDE; j++) {
    for (int i = 0; i < CELLS_PER_SIDE; i++) {
      int a = j * POINTS_PER_SIDE + i;
      int b = a + POINTS_PER_SIDE;
      int c = a + 1;
      int d = b + 1;

      mesh.indices[t++] = a;  // triangle 1
      mesh.indices[t++] = b;
      mesh.indices[t++] = c;

      mesh.indices[t++] = c;  // triangle 2
      mesh.indices[t++] = b;
      mesh.indices[t++] = d;
    }
  }

  // ==== normals ==== //
  mesh.normals = (float *)RL_MALLOC(mesh.vertexCount * 3 * sizeof(float));
  for (int v = 0; v < mesh.vertexCount; v++) {
    GridCoord g   = unpackId(chunk.heightPoints[v]);
    int64_t left  = packId(g.ix - 1, g.iz);  // -X, left
    int64_t right = packId(g.ix + 1, g.iz);  // +X, right
    int64_t down  = packId(g.ix, g.iz - 1);  // -Z, down
    int64_t up    = packId(g.ix, g.iz + 1);  // +Z, up

    float hL = terrain.getHeight(left);
    float hR = terrain.getHeight(right);
    float hD = terrain.getHeight(down);
    float hU = terrain.getHeight(up);

    Vector3 n = Vector3Normalize({hL - hR, 2.0f * POINT_SPACE_M, hD - hU});
    mesh.normals[v * 3]     = n.x;
    mesh.normals[v * 3 + 1] = n.y;
    mesh.normals[v * 3 + 2] = n.z;
  }

  UploadMesh(&mesh, false);
  return mesh;
}
