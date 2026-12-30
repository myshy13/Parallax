#include "world.hpp"
#include "Camera/viewpoint.hpp"
#include "Lighting/light.hpp"
#include "Objects/objects.hpp"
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
// The hull's bottom corners also place the wreck on the ground.
constexpr BoundingBox SHIP_HULL_BOUNDS{{-5.0f, 0.0f, -1.6f},
                                       {2.9f, 2.6f, 1.6f}};
constexpr BoundingBox SHIP_CENTRE_BOUNDS[] = {
    SHIP_HULL_BOUNDS,
    {{2.9f, 0.25f, -1.45f}, {4.3f, 2.35f, 1.45f}},    // nose, back half
    {{4.3f, 0.48f, -1.05f}, {5.7f, 1.88f, 1.05f}},    // nose, front half
    {{-4.5f, 2.6f, -0.83f}, {3.8f, 3.06f, 0.83f}},    // cockpit and spine
    {{-5.75f, 0.67f, -0.75f}, {-5.0f, 2.17f, 0.75f}}  // main nozzle
};
// Parts on the +Z side; each also gets a mirrored box on the -Z side.
// Thin planks for the wings, so the space under them stays open.
constexpr BoundingBox SHIP_SIDE_BOUNDS[] = {
    {{-4.7f, 0.62f, 1.9f}, {1.35f, 2.22f, 3.54f}},    // engine
    {{-3.95f, 1.14f, 3.54f}, {-0.36f, 1.53f, 5.0f}},  // wing, inner half
    {{-4.1f, 1.12f, 5.0f}, {-1.4f, 1.4f, 5.95f}},     // wing, outer half
    {{-4.1f, 1.12f, 5.95f}, {-2.15f, 2.07f, 6.43f}},  // winglet
    {{-5.14f, 2.15f, 1.03f}, {-2.4f, 4.23f, 1.91f}}   // tail fin
};

constexpr float SHIP_SINK_DEPTH      = .5f;
constexpr float SHIP_CRASH_ROLL_DEG  = 6.5f;
constexpr float SHIP_CRASH_PITCH_DEG = -13.0f;

// the same box on the other side of the ship's centre line
static constexpr BoundingBox mirrorZ(const BoundingBox &box) {
  return {{box.min.x, box.min.y, -box.max.z},
          {box.max.x, box.max.y, -box.min.z}};
}

Viewpoint World::placeShipOnTerrain() const {
  Vector2 shipGroundPos =
      hashShipPosition(seed);  // y equates to z in a 3d context
  Vector3 shipScale = objects.getScale(ObjectId::Ship);
  Matrix scale      = MatrixScale(shipScale.x, shipScale.y, shipScale.z);
  // nose (+X) faces away from spawn, which is assumed to be the origin
  Matrix yaw       = MatrixRotateY(-atan2f(shipGroundPos.y, shipGroundPos.x));
  Matrix crashTilt = MatrixRotateXYZ(
      {SHIP_CRASH_PITCH_DEG * DEG2RAD, 0, SHIP_CRASH_ROLL_DEG * DEG2RAD});
  Matrix footprint = scale * crashTilt * yaw *
                     MatrixTranslate(shipGroundPos.x, 0, shipGroundPos.y);

  // Hull bottom corners in order round the box, so 0-2 and 1-3 are diagonals.
  Vector3 lo         = SHIP_HULL_BOUNDS.min;
  Vector3 hi         = SHIP_HULL_BOUNDS.max;
  Vector3 corners[4] = {
      {lo.x, 0, lo.z}, {hi.x, 0, lo.z}, {hi.x, 0, hi.z}, {lo.x, 0, hi.z}};
  float tiltY[4];  // each corner's height from the crash tilt alone
  for (int i = 0; i < 4; i++) {
    corners[i]   = Vector3Transform(corners[i], footprint);
    tiltY[i]     = corners[i].y;
    corners[i].y = getTerrain().getHeightAt(corners[i].x, corners[i].z);
  }

  Vector3 normal = Vector3Normalize(
      Vector3CrossProduct(corners[2] - corners[0], corners[3] - corners[1]));
  if (normal.y < 0) normal = Vector3Negate(normal);

  Vector3 centre = Vector3Zero();
  for (const auto &c : corners) centre += c;
  centre /= 4.0f;

  // Height of the plane through centre at (x, z), from dot(normal, Q - centre) = 0.
  auto planeYAt = [&](float x, float z) {
    return centre.y -
           (normal.x * (x - centre.x) + normal.z * (z - centre.z)) / normal.y;
  };

  float maxGap = -INFINITY;
  for (int i = 0; i < 4; i++) {
    const Vector3 &c = corners[i];
    maxGap           = std::max(maxGap, planeYAt(c.x, c.z) + tiltY[i] - c.y);
  }

  float shipY =
      planeYAt(shipGroundPos.x, shipGroundPos.y) - maxGap - SHIP_SINK_DEPTH;
  Matrix groundTilt =
      QuaternionToMatrix(QuaternionFromVector3ToVector3({0, 1, 0}, normal));

  return Viewpoint{{shipGroundPos.x, shipY, shipGroundPos.y},
                   QuaternionFromMatrix(crashTilt * yaw * groundTilt)};
}

World::World(Renderer &renderer)
    : seed(rand()),
      renderer(renderer),
      objects(renderer.getShader()),
      lighting(renderer.getLighting()),
      terrain(seed) {
  groundMaterial                                  = LoadMaterialDefault();
  groundMaterial.maps[MATERIAL_MAP_DIFFUSE].color = WHITE;
  groundMaterial.shader                           = renderer.getGroundShader();

  shipPose = placeShipOnTerrain();
  objects.setRest(ObjectId::Ship, shipPose);
  Matrix shipMatrix = poseMatrix(objects.getScale(ObjectId::Ship), shipPose);
  // ==== colliders ==== //
  for (const BoundingBox &bounds : SHIP_CENTRE_BOUNDS)
    colliders.push_back(GetOBBFromMatrix(shipMatrix, bounds));
  for (const BoundingBox &bounds : SHIP_SIDE_BOUNDS) {
    colliders.push_back(GetOBBFromMatrix(shipMatrix, bounds));
    colliders.push_back(GetOBBFromMatrix(shipMatrix, mirrorZ(bounds)));
  }

  Shader shader     = renderer.getGroundShader();
  int seedOffsetLoc = GetShaderLocation(shader, "seedOffset");

  Vector2 seedOffset = hashSeed(seed);
  SetShaderValue(shader, seedOffsetLoc, &seedOffset, SHADER_UNIFORM_VEC2);

  GroundColours ground = hashGroundColours(seed);
  dustColour           = ground.dustColour;
  int dustDarkLoc      = GetShaderLocation(shader, "dustDark");
  int dustLightLoc     = GetShaderLocation(shader, "dustLight");
  int rockColourLoc    = GetShaderLocation(shader, "rockColour");

  Vector4 dustDarkV   = ColorNormalize(ground.dustDark);
  Vector4 dustLightV  = ColorNormalize(ground.dustLight);
  Vector4 rockColourV = ColorNormalize(ground.rockColour);

  SetShaderValue(shader, dustDarkLoc, &dustDarkV, SHADER_UNIFORM_VEC3);
  SetShaderValue(shader, dustLightLoc, &dustLightV, SHADER_UNIFORM_VEC3);
  SetShaderValue(shader, rockColourLoc, &rockColourV, SHADER_UNIFORM_VEC3);

  dayLengthSecs = hashDayLength(seed);
  elapsed =
      0.4f *
      dayLengthSecs;  // player first starts in the world just before midday

  skyColour = hashSkyColour(seed);

  renderer.getSky().setCloudOrigin(hashCloudOrigin(seed));
}

// yaw in radians
void World::placeOnGround(ObjectId object, Vector2 groundPos, float yaw) {
  float yPos             = terrain.getHeightAt(groundPos.x, groundPos.y);
  Vector3 objectPosition = Vector3{groundPos.x, yPos, groundPos.y};
  constexpr Vector3 up   = {0, 1, 0};
  Quaternion rotation    = QuaternionFromVector3ToVector3(
      up, terrain.getNormalAt(groundPos.x, groundPos.y));
  rotation = QuaternionMultiply(rotation, QuaternionFromAxisAngle(up, yaw));
  objects.setRest(object, Viewpoint{objectPosition, rotation, WHITE});
}

void World::update(float dt, Vector3 playerPos, Vector3 cameraPos,
                   float viewRadius) {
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
  // Ambient from above is the sky's colour, dimmed with the sky; from below it
  // is sunlight bounced off the dust, so it is warm and gone at night.
  float ambientLevel =
      std::lerp(AMBIENT_NIGHT_FLOOR, AMBIENT_DAY_CEIL, skyFactor);
  Color skyAmbient    = ColorBrightness(skyColour, ambientLevel - 1.0f);
  Color groundAmbient = ColorBrightness(ColorTint(dustColour, tintedSun),
                                        dayFactor * GROUND_BOUNCE - 1.0f);
  lighting.setAmbient(skyAmbient, groundAmbient);

  // The sky follows skyFactor (twilight); direct sun on the ground follows
  // dayFactor.
  Color dimmedSkyColour = ColorBrightness(skyColour, skyFactor - 1.0f);
  Color dimmedSunColour = ColorBrightness(tintedSun, skyFactor - 1.0f);
  Color haze            = ColorBrightness(WHITE, skyFactor - 1.0f);
  Color horizonColour   = ColorLerp(dimmedSkyColour, haze, HORIZON_HAZE);
  renderer.getSky().update(dt, dimmedSkyColour, horizonColour, sunDirection,
                           dimmedSunColour);
  float fogEnd   = viewRadius - FOG_END_MARGIN;
  float fogStart = fogEnd - FOG_START_MARGIN;
  lighting.setFog(horizonColour, fogStart, fogEnd);

  // ==== build missing chunk meshes, nearest first ==== //
  std::vector<const Chunk *> missing;
  for (const Chunk *c : terrain.getChunks(cameraPos, viewRadius)) {
    if (!chunkMeshes.contains(packId(c->cx, c->cz))) missing.push_back(c);
  }

  // make sure the player chunk is loaded, in case the free-cam gets too far
  const Chunk *playerChunk = terrain.getChunkAt(playerPos.x, playerPos.z);
  if (!chunkMeshes.contains(packId(playerChunk->cx, playerChunk->cz)) &&
      std::find(missing.begin(), missing.end(), playerChunk) == missing.end())
    missing.push_back(playerChunk);

  // squared distance from the viewer to the chunk's centre (X and Z only)
  auto distSq = [&](const Chunk *c) {
    float dx = (c->cx + 0.5f) * CHUNK_SIZE_M - cameraPos.x;
    float dz = (c->cz + 0.5f) * CHUNK_SIZE_M - cameraPos.z;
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
       terrain.getChunks(cameraPos, viewRadius + UNLOAD_MARGIN_M)) {
    keep.insert(packId(c->cx, c->cz));
  }

  keep.insert(packId(playerChunk->cx, playerChunk->cz));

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
  objects.draw(renderer);
  for (auto &[key, mesh] : chunkMeshes)
    renderer.submit(DrawCommand{&mesh, &groundMaterial, MatrixIdentity()});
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
  // unload chunk meshes
  for (auto c : chunkMeshes) UnloadMesh(c.second);

  RL_FREE(groundMaterial.maps);  // maps only; the shader is Renderer's
}

constexpr float TAU          = 2.f * PI;
constexpr float SUN_MODIFIER = .2f;

Vector3 World::getSunDirection() const {
  float phase = getDayPhase();
  float angle = (0.5 - phase) * TAU;

  Vector3 vector = {std::sin(angle), std::cos(angle), SUN_MODIFIER};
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

void World::setPose(ObjectId id, const Viewpoint &pose) {
  objects.setPose(id, pose);
}

void World::resetPoses() { objects.resetPoses(); }
