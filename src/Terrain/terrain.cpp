#include "terrain.hpp"
#include "heightPoints.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <raylib.h>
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

      int64_t key = packId(cx, cz);
      auto it     = cache.find(key);
      if (it != cache.end()) {
        result.push_back(&it->second);
        continue;
      }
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
      it = cache.emplace(key, std::move(chunk)).first;
      result.push_back(&it->second);
    }
  }
  return result;
}

float Terrain::getHeight(int64_t id) const {
  GridCoord g = unpackId(id);
  float x     = g.ix * POINT_SPACE_M;
  float z     = g.iz * POINT_SPACE_M;

  float n = noise.fbm(x * FREQ, z * FREQ, OCTAVES);
  return n * HEIGHT_SCALE_M;
}

Vector3 Terrain::getPosition(int64_t id) const {
  GridCoord g = unpackId(id);
  float x     = g.ix * POINT_SPACE_M;
  float z     = g.iz * POINT_SPACE_M;

  float y = getHeight(id);
  return Vector3{x, y, z};
}
