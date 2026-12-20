#pragma once

#include <cstddef>
#include <iterator>

enum class ItemType { Tracker, Count };

struct Item {
  ItemType type;
};

// one name per ItemType, in the same order
constexpr const char *ITEM_NAMES[] = {"Tracker"};
static_assert(std::size(ITEM_NAMES) == static_cast<std::size_t>(ItemType::Count),
              "every ItemType needs a name");

inline const char *itemName(ItemType type) {
  return ITEM_NAMES[static_cast<std::size_t>(type)];
}
