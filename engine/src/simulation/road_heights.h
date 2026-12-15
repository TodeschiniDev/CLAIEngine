// Heights along the roads (inside build_roads): each road's profile, and the junctions' heights.
#pragma once
#include "road.h"

// The road's height at each sample: the ground ('natural') smoothed over 8 m each way, except at 'pinned'
// samples (their height already in y); at most 'climb' (m per m) between samples. A loop meets itself at one height.
void road_profile(const std::vector<double>& natural, std::vector<uint8_t> pinned, std::vector<double>& y, bool closed, double climb);
// Each junction at the mean height its roads have there on their own; then junctions on one road are pulled
// toward each other until the road can climb from one to the next (its own limit) outside their flat parts.
void junction_heights(const TerrainConfig& base, const std::vector<RoadShape>& shapes, std::vector<RoadJunction>& junctions);
