#pragma once
#include <cstdint>

// ==== height point ids ==== //
struct GridCoord {
  int ix, iz;
};

// ix in the top 32 bits, iz in the bottom 32
inline int64_t packId(int ix, int iz) {
  return (int64_t(ix) << 32) | int64_t(uint32_t(iz));
}

inline GridCoord unpackId(int64_t id) {
  return {int(id >> 32), int(uint32_t(id))};
}
