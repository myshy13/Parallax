#include "Terrain/terrain.hpp"
#include "Terrain/heightPoints.hpp"
#include <cstdio>
#include <cmath>
#include <climits>
int main(int argc, char**) {
  Terrain t(99);
  int rep = 0;
  for (int ix = 0; ix < 100; ix++) rep += std::fabs(t.getHeight(packId(ix, 3)) - t.getHeight(packId(ix + 12800, 3))) < 1e-2f;
  std::printf("approx repeat (<1cm) after 25600 m: %d/100\n", rep);
  Vector3 p = t.getPosition(packId(20000001, 0));
  std::printf("ix=20000001 x=%.1f exact 40000002\n", p.x);
  std::printf("h(INT_MAX,0)=%g\n", t.getHeight(packId(INT_MAX, 0)));
  if (argc > 1) { auto v = t.getChunks({5e9f, 0, 0}, 1); std::printf("cx=%d n=%zu\n", v.empty()?0:v[0]->cx, v.size()); }
  auto n = t.getChunks({0, 0, 0}, NAN); std::printf("NaN radius -> %zu chunks\n", n.size());
  auto neg = t.getChunks({0, 0, 0}, -5); std::printf("negative radius -> %zu chunks\n", neg.size());
}
