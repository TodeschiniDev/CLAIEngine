// Finding where roads meet (inside build_roads): crossings (X) and a road's end on another (T).
#pragma once
#include "road.h"

// Junctions of the roads' middle lines (x, z only): where two cross, or an end touches another (the strips
// meet: within both half widths and a meter). Close ones become one.
std::vector<RoadJunction> find_junctions(const std::vector<RoadShape>& shapes);
// A road ending at a junction away from its middle goes on to the middle (its strip meets the junction).
void reach_junctions(std::vector<RoadShape>& shapes, std::vector<RoadJunction>& junctions);
// Reach, kind and outline (the asphalt with rounded corners) of a junction found above.
void shape_junction(RoadJunction& j, const std::vector<RoadShape>& shapes);
