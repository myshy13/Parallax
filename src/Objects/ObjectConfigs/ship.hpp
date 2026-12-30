#pragma once

#include <raylib.h>

// ==== ship collider bounds, in the model's own space ==== //

// the same box on the other side of the ship's centre line
inline constexpr BoundingBox mirrorZ(const BoundingBox &box) {
  return {{box.min.x, box.min.y, -box.max.z},
          {box.max.x, box.max.y, -box.min.z}};
}

// The hull's bottom corners also place the wreck on the ground.
inline constexpr BoundingBox SHIP_HULL_BOUNDS{{-5.0f, 0.0f, -1.6f},
                                              {2.9f, 2.6f, 1.6f}};

// ==== parts on the +Z side, mirrored in SHIP_BOUNDS ==== //
inline constexpr BoundingBox SHIP_ENGINE_BOUNDS{{-4.7f, 0.62f, 1.9f},
                                                {1.35f, 2.22f, 3.54f}};
// Thin planks for the wings, so the space under them stays open.
inline constexpr BoundingBox SHIP_WING_INNER_BOUNDS{{-3.95f, 1.14f, 3.54f},
                                                    {-0.36f, 1.53f, 5.0f}};
inline constexpr BoundingBox SHIP_WING_OUTER_BOUNDS{{-4.1f, 1.12f, 5.0f},
                                                    {-1.4f, 1.4f, 5.95f}};
inline constexpr BoundingBox SHIP_WINGLET_BOUNDS{{-4.1f, 1.12f, 5.95f},
                                                 {-2.15f, 2.07f, 6.43f}};
inline constexpr BoundingBox SHIP_FIN_BOUNDS{{-5.14f, 2.15f, 1.03f},
                                             {-2.4f, 4.23f, 1.91f}};

inline constexpr BoundingBox SHIP_BOUNDS[] = {
    // ==== centre ==== //
    SHIP_HULL_BOUNDS,
    {{2.9f, 0.25f, -1.45f}, {4.3f, 2.35f, 1.45f}},     // nose, back half
    {{4.3f, 0.48f, -1.05f}, {5.7f, 1.88f, 1.05f}},     // nose, front half
    {{-4.5f, 2.6f, -0.83f}, {3.8f, 3.06f, 0.83f}},     // cockpit and spine
    {{-5.75f, 0.67f, -0.75f}, {-5.0f, 2.17f, 0.75f}},  // main nozzle
    // ==== both sides ==== //
    SHIP_ENGINE_BOUNDS,
    mirrorZ(SHIP_ENGINE_BOUNDS),
    SHIP_WING_INNER_BOUNDS,
    mirrorZ(SHIP_WING_INNER_BOUNDS),
    SHIP_WING_OUTER_BOUNDS,
    mirrorZ(SHIP_WING_OUTER_BOUNDS),
    SHIP_WINGLET_BOUNDS,
    mirrorZ(SHIP_WINGLET_BOUNDS),
    SHIP_FIN_BOUNDS,
    mirrorZ(SHIP_FIN_BOUNDS),
};
