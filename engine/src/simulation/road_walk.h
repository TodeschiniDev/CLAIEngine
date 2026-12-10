// Sidewalks (calçada): a band ROAD_CURB above the road on both sides of the roads that have one (Road::sidewalk),
// the curb's face at the road's edge and a small face at the outer edge. They stop where a road enters a
// junction and go around the junction's corners instead. Triangles in world coordinates, the same for the
// drawing and the physics (a still mesh in each terrain chunk). The ground under them is the road's flat part.
#pragma once
#include "road.h"

constexpr double ROAD_CURB = 0.15;  // sidewalk height over the road (meters)

// Fills n.walk from the road shapes and junctions (after their heights).
void build_walks(RoadNetwork& n);
// The physics' sidewalk triangles (the curb as a 60 cm ramp: no hop) whose middle is inside the square x0..x0 + size, z0..z0 + size (9 numbers each).
std::vector<float> walk_in(const RoadNetwork& n, double x0, double z0, double size);
