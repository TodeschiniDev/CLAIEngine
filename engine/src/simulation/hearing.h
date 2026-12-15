#pragma once
#include "physics.h"
#include <string>

struct World;
struct Object;

// Still things (walls, the ground of a hill) between a and b, up to 3: each muffles a sound. A wall is counted
// once however thick (up to THICK); the ends (0.25 m) do not count: a sound on a wall is not behind it.
int walls_between(const World& w, Vector3 a, Vector3 b);
// What it stands on: "road", "terrain", a piece's archetype, or "" in the air.
std::string ground_under(const World& w, const Object& o);
