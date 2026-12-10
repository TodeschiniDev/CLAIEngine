// Water: the sea is flat at height 0 around the island (terrain.cpp sinks the edges under it). For now a
// character (capsule) only wades in up to its waist (the middle of the capsule): the part of its motion
// heading into deeper water is taken away, so along the shore it slides instead of stopping. Swimming waits
// for the owner's animations.
#pragma once

struct World;

constexpr double SEA_LEVEL = 0;

// Before the physics step, for every movable character standing on the terrain.
void wade(World& m);
// How deep the water is at x, z (0 = dry ground).
double water_depth(const World& m, double x, double z);
