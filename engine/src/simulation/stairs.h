// Stairs as one piece (archetype { name, stairs = true, under = 0.45 }): seen as steps, walked as a smooth ramp.
// A body hitting step after step lost its speed and was in the air most of the way (measured 17/12/2026).
// The piece is a box like the others; it goes up toward its +z.
#pragma once
#include <cstdint>
#include <vector>

struct StairSide {
    double half_x, half_y, half_z;
    double under = 0;  // m: how thick it is (0 = solid down to the floor)
};

// How many steps it shows: each about 19 cm high.
int stair_steps(double half_y);
// The step i (0 = the first): middle and half sides, from the middle of the piece.
void stair_step(const StairSide& s, int i, double middle[3], double half[3]);
// What bodies, shots and the map of paths touch: the ramp, with a flat end at the top.
void stair_ramp(const StairSide& s, std::vector<float>& points, std::vector<uint32_t>& triangles);
