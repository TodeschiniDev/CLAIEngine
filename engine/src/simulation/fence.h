// Walls and fences drawn point by point (fence{} in placed.lua, written by the editor): the engine makes their blocks,
// following the ground; a gap is where a gate goes. A change makes only the blocks that differ again.
#pragma once
#include "world.h"
#include <string>
#include <vector>

// The blocks of a fence on that world's ground now, named "<fence>_<n>". Kinds: "wall", "wood", "wire" (archetypes
// fence_wall, fence_wood, fence_wire, when the level has them: their color).
// gates: also what its gates are (gates.h); their leaves are the last blocks, "<fence>_gate<gap>" (fence_gate).
std::vector<Placement> fence_pieces(const Fence& f, const World& w, std::vector<Gate>* gates = nullptr, std::vector<FenceSkin>* skins = nullptr);
// The world's fences are these now: makes and takes out blocks. Also after the ground changed.
void set_fences(World& w, const std::vector<Fence>& fences);
// How many stretches it has, and the one nearest to x, z: how far along it (0 to 1) and how far from it (m).
int fence_stretches(const Fence& f);
int fence_near(const Fence& f, double x, double z, double& along, double& away);
double fence_length(const Fence& f, int stretch);
bool fence_kind(const std::string& kind);
// The gaps of 'next' (the points changed) where they were in 'before', each on its nearest stretch.
void keep_gaps(const Fence& before, Fence& next);
// "" = read: points "x z x z ...", gaps "stretch along width ...", gates "0 2" = the gaps with one (from fence{}).
std::string read_fence(const std::string& points, const std::string& gaps, const std::string& gates, Fence& f);
