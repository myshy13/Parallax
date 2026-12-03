// Tests for Terrain / packId / unpackId, judged against docs/TERRAIN.md.
#include "Terrain/terrain.hpp"
#include "Terrain/heightPoints.hpp"
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <set>
#include <utility>
#include <vector>

static int fails = 0, checks = 0;
#define CHECK(cond, ...)                                           \
  do {                                                             \
    ++checks;                                                      \
    if (!(cond)) {                                                 \
      ++fails;                                                     \
      std::printf("FAIL %s:%d: %s | ", __FILE__, __LINE__, #cond); \
      std::printf(__VA_ARGS__);                                    \
      std::printf("\n");                                           \
    }                                                              \
  } while (0)

using Set = std::set<std::pair<int, int>>;

// Independent reference: chunk kept iff its [cx*32,(cx+1)*32] x [cz*32,(cz+1)*32] rect is within radius (closed).
static Set reference(double x, double z, double r) {
  Set s;
  int lo  = (int)std::floor((x - r) / CHUNK_SIZE_M) - 3,
      hi  = (int)std::floor((x + r) / CHUNK_SIZE_M) + 3;
  int loz = (int)std::floor((z - r) / CHUNK_SIZE_M) - 3,
      hiz = (int)std::floor((z + r) / CHUNK_SIZE_M) + 3;
  for (int cx = lo; cx <= hi; cx++)
    for (int cz = loz; cz <= hiz; cz++) {
      double x0 = cx * (double)CHUNK_SIZE_M, x1 = x0 + CHUNK_SIZE_M;
      double z0 = cz * (double)CHUNK_SIZE_M, z1 = z0 + CHUNK_SIZE_M;
      double dx = x < x0 ? x0 - x : (x > x1 ? x - x1 : 0);
      double dz = z < z0 ? z0 - z : (z > z1 ? z - z1 : 0);
      if (dx * dx + dz * dz <= r * r) s.insert({cx, cz});
    }
  return s;
}

static Set got(Terrain &t, float x, float y, float z, float r) {
  Set s;
  for (const Chunk *c : t.getChunks({x, y, z}, r)) s.insert({c->cx, c->cz});
  return s;
}

static void printSet(const char *name, const Set &s) {
  std::printf("    %s {", name);
  for (auto &p : s) std::printf("(%d,%d)", p.first, p.second);
  std::printf("}\n");
}

static void testPack() {
  const int vals[] = {0,          1,       -1,      2,           -2,
                      16,         -16,     12345,   -12345,      1 << 20,
                      -(1 << 20), INT_MAX, INT_MIN, INT_MAX - 1, INT_MIN + 1};
  for (int a : vals)
    for (int b : vals) {
      GridCoord g = unpackId(packId(a, b));
      CHECK(g.ix == a && g.iz == b, "pack(%d,%d) -> (%d,%d)", a, b, g.ix, g.iz);
    }
  // Distinct inputs give distinct ids (sample), and layout matches spec: ix top 32, iz bottom 32.
  std::set<int64_t> ids;
  for (int a = -20; a <= 20; a++)
    for (int b = -20; b <= 20; b++) ids.insert(packId(a, b));
  CHECK(ids.size() == 41u * 41u, "collisions: %zu ids", ids.size());
  CHECK(packId(1, 0) == (int64_t(1) << 32), "layout");
  CHECK(packId(0, -1) == int64_t(0xFFFFFFFFu),
        "iz=-1 must not sign-extend into ix");
  CHECK(packId(-1, 0) == int64_t(-1) * (int64_t(1) << 32), "ix=-1");
}

static void testSeeds() {
  Terrain a(42), b(42), c(43);
  int same = 0, diff = 0, n = 0;
  for (int ix = -300; ix <= 300; ix += 7)
    for (int iz = -300; iz <= 300; iz += 11) {
      int64_t id = packId(ix, iz);
      float ha = a.getHeight(id), hb = b.getHeight(id), hc = c.getHeight(id);
      same += (ha == hb);
      diff += (ha != hc);
      n++;
    }
  CHECK(same == n, "same seed: %d/%d equal", same, n);
  CHECK(diff > n * 9 / 10, "different seed: only %d/%d differ", diff, n);
  // Seed is int64_t per spec: seeds differing only in the high 32 bits should give different terrain.
  Terrain hi1(1), hi2((int64_t(1) << 32) | 1);
  int hiDiff = 0;
  for (int ix = 1; ix < 200; ix += 3)
    hiDiff += hi1.getHeight(packId(ix, ix * 3 + 1)) !=
              hi2.getHeight(packId(ix, ix * 3 + 1));
  CHECK(hiDiff > 0,
        "seeds 1 and 2^32+1 give identical terrain (%d differ of 67)", hiDiff);
}

static void testChunkContents(Terrain &t, int cx, int cz) {
  const Chunk *c = nullptr;
  float x        = cx * CHUNK_SIZE_M + CHUNK_SIZE_M / 2.0f,
        z        = cz * CHUNK_SIZE_M + CHUNK_SIZE_M / 2.0f;
  for (const Chunk *p : t.getChunks({x, 0, z}, 0.5f))
    if (p->cx == cx && p->cz == cz) c = p;
  CHECK(c != nullptr, "chunk (%d,%d) not returned", cx, cz);
  if (!c) return;
  CHECK(c->heightPoints.size() == size_t(POINTS_PER_SIDE * POINTS_PER_SIDE),
        "size %zu", c->heightPoints.size());
  bool ok = true;
  for (int j = 0; j < POINTS_PER_SIDE && ok; j++)
    for (int i = 0; i < POINTS_PER_SIDE && ok; i++) {
      GridCoord g = unpackId(c->heightPoints[j * POINTS_PER_SIDE + i]);
      ok          = g.ix == cx * (POINTS_PER_SIDE - 1) + i &&
                    g.iz == cz * (POINTS_PER_SIDE - 1) + j;
      if (!ok)
        std::printf("    chunk(%d,%d) [%d,%d] -> (%d,%d)\n", cx, cz, i, j, g.ix,
                    g.iz);
    }
  CHECK(ok, "row-major ids for chunk (%d,%d)", cx, cz);
  // First and last point sit on the chunk's world corners.
  Vector3 p0 = t.getPosition(c->heightPoints.front()),
          p1 = t.getPosition(c->heightPoints.back());
  CHECK(p0.x == cx * CHUNK_SIZE_M && p0.z == cz * CHUNK_SIZE_M,
        "corner0 (%g,%g)", p0.x, p0.z);
  CHECK(p1.x == (cx + 1) * CHUNK_SIZE_M && p1.z == (cz + 1) * CHUNK_SIZE_M,
        "corner1 (%g,%g)", p1.x, p1.z);
}

static const Chunk *chunkAt(Terrain &t, int cx, int cz) {
  for (const Chunk *p : t.getChunks({cx * 32.f + 16, 0, cz * 32.f + 16}, 0))
    if (p->cx == cx && p->cz == cz) return p;
  return nullptr;
}

// Shared border between (cx,cz) and its +X neighbour, and its +Z neighbour.
static void testBorders(Terrain &t, int cx, int cz) {
  const Chunk *a = chunkAt(t, cx, cz), *r = chunkAt(t, cx + 1, cz),
              *u = chunkAt(t, cx, cz + 1);
  CHECK(a && r && u, "missing chunks near (%d,%d)", cx, cz);
  if (!(a && r && u)) return;
  constexpr int N = POINTS_PER_SIDE;
  bool ok         = true;
  for (int k = 0; k < N; k++) {
    int64_t ea = a->heightPoints[k * N + (N - 1)],
            er = r->heightPoints[k * N + 0];
    int64_t na = a->heightPoints[(N - 1) * N + k],
            nu = u->heightPoints[0 * N + k];
    Vector3 pa = t.getPosition(ea), pr = t.getPosition(er),
            qa = t.getPosition(na), qu = t.getPosition(nu);
    if (ea != er || na != nu || pa.x != pr.x || pa.y != pr.y || pa.z != pr.z ||
        qa.x != qu.x || qa.y != qu.y || qa.z != qu.z) {
      ok = false;
      std::printf("    border mismatch at (%d,%d) k=%d\n", cx, cz, k);
    }
  }
  CHECK(ok, "border (%d,%d)", cx, cz);
}

static void testGetChunks() {
  Terrain t(7);
  struct C {
    float x, y, z, r;
  };
  const C cases[] = {
      {16, 0, 16, 1},
      {-16, 0, 16, 1},
      {16, 0, -16, 1},
      {-16, 0, -16, 1},  // quadrants
      {100, 0, -70, 10},
      {-100, 0, 70, 10},
      {-500.5f, 0, -333.25f, 40},  // negative coords
      {16, 0, 16, 0},
      {-16, 0, -16, 0},
      {5, 0, 5, 5},
      {5, 0, 5, 200},  // radius 0, small, large
      {0, 0, 0, 1},
      {32, 0, 32, 1},
      {-32, 0, -32, 1},
      {64, 0, -32, 50},  // corners, r > 0
      {16, 999, 16, 20},
      {16, -999, 16, 20},  // y ignored
      {0, 0, 0, 0},
      {32, 0, 16, 0},
      {-32, 0, 16, 0},
      {16, 0, 0, 0},  // on edge/corner, r = 0
      {40, 0, 16, 8},
      {-24, 0, 16, 8},
      {16, 0, 0, 16},  // circle reaches edge exactly
      {16, 0, 16, 16},
      {16, 0, 16, 32.0f * std::sqrt(2.0f) / 2},  // tangent to edges
  };
  for (const C &c : cases) {
    Set g = got(t, c.x, c.y, c.z, c.r), ref = reference(c.x, c.z, c.r);
    CHECK(g == ref,
          "getChunks(centre=(%g,%g,%g), r=%g): got %zu chunks, reference %zu",
          c.x, c.y, c.z, c.r, g.size(), ref.size());
    if (g != ref) {
      printSet("got", g);
      printSet("ref", ref);
    }
    auto v = t.getChunks({c.x, c.y, c.z}, c.r);
    CHECK(v.size() == g.size(), "duplicates in result (%zu vs %zu)", v.size(),
          g.size());
  }
  // y must not matter at all.
  CHECK(got(t, 10, 0, 10, 50) == got(t, 10, 1e6f, 10, 50),
        "centre.y changes result");
  // Pseudo-random fuzz against the reference (non-edge values).
  uint32_t s = 12345;
  auto rnd   = [&] {
    s = s * 1664525u + 1013904223u;
    return (s >> 8) / float(1 << 24);
  };
  int fuzzFails = 0;
  for (int i = 0; i < 2000; i++) {
    float x = (rnd() - 0.5f) * 2000, z = (rnd() - 0.5f) * 2000, r = rnd() * 120;
    if (got(t, x, 0, z, r) != reference(x, z, r)) {
      if (fuzzFails++ < 3)
        std::printf("    fuzz mismatch x=%.9g z=%.9g r=%.9g\n", x, z, r);
    }
  }
  CHECK(fuzzFails == 0, "fuzz: %d/2000 mismatches", fuzzFails);
}

static void testCache() {
  Terrain t(3);
  auto v1                           = t.getChunks({0, 0, 0}, 40);
  std::vector<const Chunk *> v1copy = v1;
  // Grow the map a lot (forces rehashes), then ask again.
  for (int k = 0; k < 40; k++) t.getChunks({k * 300.f, 0, -k * 300.f}, 100);
  auto v2 = t.getChunks({0, 0, 0}, 40);
  CHECK(v1copy == v2, "addresses changed after growth (%zu vs %zu)",
        v1copy.size(), v2.size());
  bool valid = true;
  for (const Chunk *c : v1copy)
    valid &=
        c->heightPoints.size() == size_t(POINTS_PER_SIDE * POINTS_PER_SIDE);
  CHECK(valid, "old pointers no longer valid");
  // Overlapping queries share the same Chunk object.
  auto a = t.getChunks({16, 0, 16}, 0), b = t.getChunks({10, 0, 10}, 0);
  CHECK(a.size() == 1 && b.size() == 1 && a[0] == b[0],
        "same chunk, different address");
}

static void testHeights() {
  Terrain t(99);
  int below = 0, above = 0, n = 0;
  float mn = 1e9f, mx = -1e9f;
  bool posOk = true;
  for (int ix = -2000; ix <= 2000; ix += 13)
    for (int iz = -2000; iz <= 2000; iz += 17) {
      int64_t id = packId(ix, iz);
      float h    = t.getHeight(id);
      Vector3 p  = t.getPosition(id);
      if (!(p.x == float(ix * POINT_SPACE_M) &&
            p.z == float(iz * POINT_SPACE_M) && p.y == h))
        posOk = false;
      CHECK(std::isfinite(h), "non-finite height at (%d,%d)", ix, iz);
      below += h < 0;
      above += h > 0;
      mn = std::min(mn, h);
      mx = std::max(mx, h);
      n++;
    }
  CHECK(posOk, "getPosition mismatch with lattice / getHeight");
  CHECK(below > n / 5 && above > n / 5, "below=%d above=%d of %d", below, above,
        n);
  CHECK(mn >= -HEIGHT_SCALE_M && mx <= HEIGHT_SCALE_M,
        "range [%g,%g] vs HEIGHT_SCALE_M=%d", mn, mx, HEIGHT_SCALE_M);
  CHECK(mx - mn > 0.3f * HEIGHT_SCALE_M, "range too flat [%g,%g]", mn, mx);
  std::printf("  info: %d samples, height range [%g, %g], %d below 0\n", n, mn,
              mx, below);
  // Neighbouring points vary smoothly (2 m apart): no huge jumps.
  float maxStep = 0;
  for (int ix = -500; ix < 500; ix++)
    maxStep = std::max(maxStep, std::fabs(t.getHeight(packId(ix + 1, 7)) -
                                          t.getHeight(packId(ix, 7))));
  CHECK(maxStep < 2.0f, "max step between neighbours %g m", maxStep);
  std::printf("  info: max step between neighbours %g m\n", maxStep);
  // Spec says heights come from (x, z): the noise lattice repeats every 256 cells, i.e. 256/FREQ metres.
  int period = int(256 / FREQ / POINT_SPACE_M);
  int rep    = 0;
  for (int ix = 0; ix < 100; ix++)
    rep += t.getHeight(packId(ix, 3)) == t.getHeight(packId(ix + period, 3));
  std::printf("  info: %d/100 heights repeat after %d points (%d m)\n", rep,
              period, period * POINT_SPACE_M);
  // Origin is a noise lattice corner -> exactly 0 for every seed.
  std::printf("  info: height at origin seed 99 = %g, seed 5 = %g\n",
              t.getHeight(packId(0, 0)), Terrain(5).getHeight(packId(0, 0)));
  // Far from origin: x/z lose precision as floats.
  int big    = 10'000'001;
  Vector3 pb = t.getPosition(packId(big, 0));
  std::printf("  info: getPosition(ix=%d).x = %.1f (exact %lld)\n", big, pb.x,
              (long long)big * POINT_SPACE_M);
}

// ==== getHeightAt / getNormalAt ==== //
static void testHeightAt() {
  Terrain t(21);
  constexpr float EPS = 1e-3f;
  float step          = float(POINT_SPACE_M);

  // Lattice points (negative and positive): getHeightAt equals getHeight.
  bool lattice = true;
  for (int ix = -40; ix <= 40; ix += 3)
    for (int iz = -40; iz <= 40; iz += 5) {
      float h = t.getHeight(packId(ix, iz));
      float a = t.getHeightAt(ix * step, iz * step);
      if (std::fabs(a - h) > EPS) {
        lattice = false;
        std::printf("    lattice (%d,%d): %g vs %g\n", ix, iz, a, h);
      }
    }
  CHECK(lattice, "getHeightAt != getHeight at lattice points");

  // Diagonal midpoint of each cell is (hB + hC) / 2, B = (ix, iz+1), C = (ix+1, iz).
  bool diag = true;
  for (int ix = -30; ix <= 30; ix += 7)
    for (int iz = -30; iz <= 30; iz += 5) {
      float hB  = t.getHeight(packId(ix, iz + 1));
      float hC  = t.getHeight(packId(ix + 1, iz));
      float mid = t.getHeightAt((ix + 0.5f) * step, (iz + 0.5f) * step);
      if (std::fabs(mid - (hB + hC) / 2) > EPS) {
        diag = false;
        std::printf("    diag (%d,%d): %g vs %g\n", ix, iz, mid, (hB + hC) / 2);
      }
    }
  CHECK(diag, "diagonal midpoint != (hB + hC) / 2");

  // Both triangles of a cell: centroid height is the mean of its 3 corners.
  float hA = t.getHeight(packId(3, 4)), hB = t.getHeight(packId(3, 5)),
        hC = t.getHeight(packId(4, 4)), hD = t.getHeight(packId(4, 5));
  CHECK(std::fabs(t.getHeightAt(3 * step + step / 3, 4 * step + step / 3) -
                  (hA + hB + hC) / 3) < EPS,
        "lower triangle centroid");
  CHECK(std::fabs(
            t.getHeightAt(3 * step + 2 * step / 3, 4 * step + 2 * step / 3) -
            (hB + hC + hD) / 3) < EPS,
        "upper triangle centroid");
}

static void testNormalAt() {
  Terrain t(21);
  bool ok = true;
  for (float x = -70.3f; x < 70; x += 1.7f)
    for (float z = -70.9f; z < 70; z += 2.3f) {
      Vector3 n = t.getNormalAt(x, z);
      float len = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
      if (!(n.y > 0 && std::fabs(len - 1) < 1e-4f)) {
        ok = false;
        std::printf("    normal at (%g,%g) = (%g,%g,%g)\n", x, z, n.x, n.y,
                    n.z);
      }
    }
  CHECK(ok, "getNormalAt must point up and be unit length");

  // Normal is perpendicular to the surface: slope from getHeightAt agrees.
  // For plane y = h(x,z), n is proportional to (-dh/dx, 1, -dh/dz).
  float x = 11.3f, z = -17.2f, d = 0.01f;  // stays inside one triangle
  Vector3 n  = t.getNormalAt(x, z);
  float dhdx = (t.getHeightAt(x + d, z) - t.getHeightAt(x - d, z)) / (2 * d);
  float dhdz = (t.getHeightAt(x, z + d) - t.getHeightAt(x, z - d)) / (2 * d);
  CHECK(std::fabs(n.x / n.y + dhdx) < 1e-2f &&
            std::fabs(n.z / n.y + dhdz) < 1e-2f,
        "normal (%g,%g,%g) vs slope (%g,%g)", n.x, n.y, n.z, dhdx, dhdz);
}

// Height must not jump across cell edges, chunk borders (multiples of 32) or the origin.
static void testHeightAtContinuity() {
  Terrain t(21);
  constexpr float E = 1e-3f;
  int bad           = 0;
  auto edge         = [&](float x0, float z0, float dx, float dz) {
    float lo = t.getHeightAt(x0 - dx * E, z0 - dz * E);
    float hi = t.getHeightAt(x0 + dx * E, z0 + dz * E);
    if (std::fabs(lo - hi) > 0.01f) {
      if (bad++ < 5)
        std::printf("    jump at (%g,%g): %g vs %g\n", x0, z0, lo, hi);
    }
  };
  // Crossing vertical (x) and horizontal (z) cell/chunk edges at odd offsets.
  for (float x = -130; x <= 130; x += 2)
    for (float z : {-71.3f, -0.4f, 0.4f, 33.7f}) edge(x, z, 1, 0);
  for (float z = -130; z <= 130; z += 2)
    for (float x : {-71.3f, -0.4f, 0.4f, 33.7f}) edge(x, z, 0, 1);
  // Crossing the cell diagonal (a + b = 1) at every cell along a line.
  for (int i = -40; i < 40; i++) {
    float x = i * 2 + 0.3f, z = 5 * 2 + 1.7f;  // fx + fz = 1.0 here
    edge(x, z, 1, 1);  // (1, 1) changes fx + fz, so it crosses the diagonal
  }
  CHECK(bad == 0, "%d discontinuities in getHeightAt", bad);

  // Walking in small steps: max step bounded by max slope * step.
  float maxJump = 0, prev = t.getHeightAt(-100.07f, -3.3f);
  for (float x = -100.0f; x < 100; x += 0.05f) {
    float h = t.getHeightAt(x, -3.3f);
    maxJump = std::max(maxJump, std::fabs(h - prev));
    prev    = h;
  }
  CHECK(maxJump < 0.2f, "max 5 cm step changed height by %g m", maxJump);
}

int main() {
  testHeightAt();
  testNormalAt();
  testHeightAtContinuity();
  testPack();
  testSeeds();
  for (int cx : {-3, -1, 0, 2})
    for (int cz : {-2, -1, 0, 1}) {
      Terrain t(11);
      testChunkContents(t, cx, cz);
      testBorders(t, cx, cz);
    }
  testGetChunks();
  testCache();
  testHeights();
  std::printf("%d/%d checks passed\n", checks - fails, checks);
  return fails ? 1 : 0;
}
