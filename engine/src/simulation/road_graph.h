// The street map the engine understands: junctions and road ends (nodes) joined by stretches of road (edges).
// For maps, minimap, GPS and, later, traffic and the people of the city. Made from the built roads.
#pragma once
#include "road.h"

struct RoadGraph {
    struct Node {
        double x = 0, z = 0;
        bool junction = false;  // else the end of a road
    };
    struct Edge {
        size_t a = 0, b = 0;  // nodes
        size_t road = 0;      // in the network
        double length = 0;    // meters along the road
    };
    std::vector<Node> nodes;  // the junctions first, in the network's order
    std::vector<Edge> edges;
};

RoadGraph road_graph(const RoadNetwork& n);
// The node closest to x, z (the graph must have nodes).
size_t road_nearest_node(const RoadGraph& g, double x, double z);
// Nodes along the shortest way from one to the other (both included); empty when there is no way.
std::vector<size_t> road_route(const RoadGraph& g, size_t from, size_t to);
