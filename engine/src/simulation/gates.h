// Gates: the leaf that closes a gap of a fence{} and slides along the wall. The fence makes it (fence.cpp); the game's
// behavior "gate" moves it with game.slide(); shut, the soldiers' paths do not go through (an area of the path map).
#pragma once
#include "world.h"

constexpr const char* GATE_LEAF = "fence_gate";  // its archetype (color, behavior "gate" when the game has one)

// Where the leaf of that gap stands when shut, and how far it slides. s0, s1: the gap along the stretch from a toward
// dx, dz; before, after: free wall on each side; side: 1 = the leaf runs on the left of the stretch, -1 = on the right.
Gate make_gate(const World& w, const std::string& name, double ax, double az, double dx, double dz, double yaw, double s0, double s1,
               double before, double after, double side, double height);
double gate_open(const Gate& g, const Object& leaf);  // 0 shut to 1 open
std::vector<NavZone> gate_zones(const World& w);      // what each gate closes on the path map, in the order of World::gates
void sync_gates(World& w);                            // the path map follows the leaves (each step, and after it is built)
