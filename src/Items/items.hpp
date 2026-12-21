#pragma once

#include <cstddef>
#include <iterator>
#include <raylib.h>

enum class ItemType { Tracker, Count };

struct Item {
  ItemType type;
};

struct ItemSpec {
  const char *name;
  const char *modelPath;
  float scale;
  Vector3 handOffset;  // from the eyes; z past -0.4 clears the body's shadow
};

// one spec per ItemType, in the same order
constexpr ItemSpec ITEM_SPECS[] = {
    {"Tracker", "assets/models/tracker.glb", 1.5f, {0.2f, -0.3f, -0.45f}}};
static_assert(std::size(ITEM_SPECS) ==
                  static_cast<std::size_t>(ItemType::Count),
              "every ItemType needs a SPEC");

inline const ItemSpec &itemSpec(ItemType type) {
  return ITEM_SPECS[static_cast<std::size_t>(type)];
}

inline const char *itemName(ItemType type) { return itemSpec(type).name; }
