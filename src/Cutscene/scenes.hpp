#pragma once

#include "Camera/viewpoint.hpp"
#include "cutscene.hpp"

// eyes: the player's view at spawn, where the cutscene hands over
// wreck: where the ship should end up
Cutscene crashCutscene(const Viewpoint &eyes, const Viewpoint &wreck);
