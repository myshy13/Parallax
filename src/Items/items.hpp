#pragma once

#include <cstddef>
#include <iterator>

enum class ItemType { Tracker, Count };

struct Item {
  ItemType type;
};

struct ItemSpec {
  const char *name;
  const char *modelPath;
  float scale;
  Vector3 handOffset;
};

// one name per ItemType, in the same order
constexpr ItemSpec ITEM_SPECS[] = {
    {"Tracker", "assets/models/tracker.glb", 1.0f, {0.25f, -0.2f, -0.6f}}};
static_assert(std::size(ITEM_SPECS) ==
                  static_cast<std::size_t>(ItemType::Count),
              "every ItemType needs a SPEC");

inline const char *itemName(ItemType type) {
  return ITEM_SPECS[static_cast<std::size_t>(type)].name;
}

inline const ItemSpec &itemSpec(ItemType type) {
  return ITEM_SPECS[static_cast<std::size_t>(type)];
}
