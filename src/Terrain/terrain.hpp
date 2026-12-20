#pragma once

#include "Terrain/Noise/noise.hpp"
#include <cstdint>
#include <raylib.h>
#include <unordered_map>
#include <vector>

struct Chunk {
  int cx, cz;
  std::vector<int64_t> heightPoints;
};

constexpr int CHUNK_SIZE_M    = 32;
constexpr int POINT_SPACE_M   = 2;
constexpr int POINTS_PER_SIDE = CHUNK_SIZE_M / POINT_SPACE_M + 1;  // 17
constexpr int HEIGHT_SCALE_M  = 10;
constexpr float FREQ          = 0.01f;
constexpr int OCTAVES         = 4;
constexpr int CELLS_PER_SIDE  = POINTS_PER_SIDE - 1;  // 16

static_assert(CHUNK_SIZE_M % POINT_SPACE_M == 0,
              "chunks must tile into whole cells");

// Three corners of one mesh triangle, counter-clockwise seen from above.
struct Triangle {
  Vector3 p0, p1, p2;
};

class Terrain {
private:
  int64_t seed;
  Noise noise;

  std::unordered_map<int64_t, Chunk> cache;

  Triangle getTriangleAt(float x, float z) const;
  const Chunk *getOrCreateChunk(int cx, int cz);

public:
  Terrain(int64_t seed);

  // copy protection
  Terrain(const Terrain &)            = delete;
  Terrain &operator=(const Terrain &) = delete;

  float getHeight(int64_t id) const;
  float getHeightAt(float x, float z) const;
  Vector3 getNormalAt(float x, float z) const;
  Vector3 getPosition(int64_t id) const;
  std::vector<const Chunk *> getChunks(Vector3 centre, float radius);
  const Chunk *getChunkAt(float x, float z);  // x/z in metres; never null
  void update(Vector3 viewpointPos);
};
