#include "terrain.hpp"
#include "heightPoints.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <raylib.h>
#include <raymath.h>
#include <unordered_map>
#include <utility>
#include <vector>

Terrain::Terrain(int64_t seed) : seed(seed), noise(seed) {}

std::vector<const Chunk *> Terrain::getChunks(Vector3 centre, float radius) {
  // centre.y is ignored

  // -1 keeps a chunk touching the low edge; the circle test drops extras
  int minCx = std::floor((centre.x - radius) / CHUNK_SIZE_M) - 1;
  int maxCx = std::floor((centre.x + radius) / CHUNK_SIZE_M);
  int minCz = std::floor((centre.z - radius) / CHUNK_SIZE_M) - 1;
  int maxCz = std::floor((centre.z + radius) / CHUNK_SIZE_M);

  std::vector<const Chunk *> result;
  for (int cx = minCx; cx <= maxCx; cx++) {
    for (int cz = minCz; cz <= maxCz; cz++) {
      float minX = cx * CHUNK_SIZE_M;
      float maxX = (cx + 1) * CHUNK_SIZE_M;
      float minZ = cz * CHUNK_SIZE_M;
      float maxZ = (cz + 1) * CHUNK_SIZE_M;

      float nearestX = std::clamp(centre.x, minX, maxX);
      float nearestZ = std::clamp(centre.z, minZ, maxZ);

      float dx = centre.x - nearestX;
      float dz = centre.z - nearestZ;

      if (dx * dx + dz * dz > radius * radius) continue;

      result.push_back(getOrCreateChunk(cx, cz));
    }
  }
  return result;
}

const Chunk *Terrain::getChunkAt(float x, float z) {
  // floor, not a cast: a cast rounds -5 / 32 to chunk 0 instead of -1
  int cx = static_cast<int>(std::floor(x / CHUNK_SIZE_M));
  int cz = static_cast<int>(std::floor(z / CHUNK_SIZE_M));
  return getOrCreateChunk(cx, cz);
}

const Chunk *Terrain::getOrCreateChunk(int cx, int cz) {
  int64_t key = packId(cx, cz);
  std::unordered_map<int64_t, Chunk>::iterator it = cache.find(key);
  if (it != cache.end()) return &it->second;

  Chunk chunk;
  chunk.cx = cx;
  chunk.cz = cz;
  chunk.heightPoints.reserve(POINTS_PER_SIDE * POINTS_PER_SIDE);
  int ix0 = cx * (POINTS_PER_SIDE - 1);
  int iz0 = cz * (POINTS_PER_SIDE - 1);
  for (int j = 0; j < POINTS_PER_SIDE; j++) {
    for (int i = 0; i < POINTS_PER_SIDE; i++) {
      chunk.heightPoints.push_back(packId(ix0 + i, iz0 + j));
    }
  }
  return &cache.emplace(key, std::move(chunk)).first->second;
}

float Terrain::getHeight(int64_t id) const {
  GridCoord g = unpackId(id);
  float x     = g.ix * POINT_SPACE_M;
  float z     = g.iz * POINT_SPACE_M;

  float n = noise.fbm(x * FREQ, z * FREQ, OCTAVES);
  return n * HEIGHT_SCALE_M;
}

float Terrain::getHeightAt(float x, float z) const {
  Triangle t = getTriangleAt(x, z);
  Vector3 n  = Vector3CrossProduct(t.p1 - t.p0, t.p2 - t.p0);

  // n . (p - p0) = 0 solved for y; n needn't be unit, n.y > 0 (faces up).
  return t.p0.y - (n.x * (x - t.p0.x) + n.z * (z - t.p0.z)) / n.y;
}

Vector3 Terrain::getNormalAt(float x, float z) const {
  Triangle t = getTriangleAt(x, z);
  return Vector3Normalize(Vector3CrossProduct(t.p1 - t.p0, t.p2 - t.p0));
}

Triangle Terrain::getTriangleAt(float x, float z) const {
  float gx = x / POINT_SPACE_M;  // grid units: one cell is one step
  float gz = z / POINT_SPACE_M;
  int ix   = std::floor(gx);
  int iz   = std::floor(gz);
  float fx = gx - ix;  // 0 to 1 across the cell
  float fz = gz - iz;

  Vector3 b = getPosition(packId(ix, iz + 1));
  Vector3 c = getPosition(packId(ix + 1, iz));

  // Same split as the mesh: diagonal b-c, triangles (a, b, c) and (c, b, d).
  if (fx + fz <= 1.0f) return {getPosition(packId(ix, iz)), b, c};
  return {c, b, getPosition(packId(ix + 1, iz + 1))};
}

Vector3 Terrain::getPosition(int64_t id) const {
  GridCoord g = unpackId(id);
  float x     = g.ix * POINT_SPACE_M;
  float z     = g.iz * POINT_SPACE_M;

  float y = getHeight(id);
  return Vector3{x, y, z};
}
