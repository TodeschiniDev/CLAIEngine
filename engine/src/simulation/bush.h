// Tall grass (archetype{ bush = true }): a placed box full of it. Nobody touches it and shots pass; sight gets lost in it.
#pragma once
#include "physics.h"

struct World;
constexpr double BUSH_HIDES = 1;  // m of it between an eye and a point: the point is not seen
// How many meters of the way from 'a' to 'b' go through tall grass.
double bush_between(const World& w, Vector3 a, Vector3 b);
