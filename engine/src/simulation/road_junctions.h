// Finding where roads meet (inside build_roads): crossings (X) and a road's end on another (T).
#pragma once
#include "road.h"

// Junctions of the roads' middle lines (x, z only): where two cross, or an end is on another (within its half
// width and a meter). Close ones become one.
std::vector<RoadJunction> find_junctions(const std::vector<RoadShape>& shapes);
// Reach, kind and outline (the asphalt with rounded corners) of a junction found above.
void shape_junction(RoadJunction& j, const std::vector<RoadShape>& shapes);
