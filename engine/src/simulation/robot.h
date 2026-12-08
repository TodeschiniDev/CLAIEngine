#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

// Robot that plays: walks an object through a route of points (x, z) by sending the same commands a player
// sends ("move x z", "jump"). Its commands go into the input queue, so a run is recorded and repeats exactly.
// When it gets stuck (moved too little), it jumps and steps aside for a moment.
struct RobotConfig {
    bool defined = false;
    std::string object;
    int player = 1;
    std::vector<std::pair<double, double>> route;
    double reach = 3;  // meters from a point that count as "arrived"
};

// Part of the state (snapshot and rewind keep it).
struct RobotState {
    bool active = false;
    size_t next = 0;           // route point it is walking to
    uint64_t check_step = 0;   // step of the last progress check
    double check_x = 0, check_z = 0;
    int sidestep = 0;          // steps left walking sideways (unsticking)
    bool done = false;
};

struct World;
struct InputEntry;
// Command for this step (empty: none). Updates the robot state. Deterministic.
std::string robot_command(World& m);
