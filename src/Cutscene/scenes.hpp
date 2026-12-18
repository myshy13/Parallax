#pragma once

#include "Camera/viewpoint.hpp"
#include "cutscene.hpp"

// eyes: the player's view at spawn, where the cutscene hands over
Cutscene crashCutscene(const Viewpoint &eyes);
