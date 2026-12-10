// A roundabout (balão) made of plain roads, the way Cities: Skylines 2 drops one on a crossing: a closed
// ring of 8 points around x, z (radius = its middle line) and every road that passed inside cut at the ring.
// The cut ends touch the ring, so they meet it as T junctions found by themselves. Pure: same on every machine.
#pragma once
#include "road.h"

// The ring takes the widest cut road's kind and width; new roads are named road_<next>, road_<next + 1>...
// ('next' comes back past the last one used). 'ring' gets the ring's name. False (roads unchanged): no road
// passes inside the circle.
bool make_roundabout(std::vector<Road>& roads, double x, double z, double radius, int& next, std::string& ring);
// A ring made by make_roundabout (closed, its points all at one distance from their middle): its radius, or 0.
double roundabout_radius(const Road& ring, double& x, double& z);
// Grows or shrinks a ring around its middle; the road ends that touched it move with it (straight out or in).
bool resize_roundabout(std::vector<Road>& roads, const std::string& ring, double radius);
