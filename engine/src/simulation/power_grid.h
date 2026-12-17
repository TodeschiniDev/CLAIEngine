// Power networks (cables{}; owner 17/12/2026, docs/decisoes/predios-da-base.md). Fences of kind "cable" are lines of poles;
// a pole within JOIN m of another line's pole joins the two (a line may start from any pole). A building is on a line when
// a pole stands within NEAR m of one of its connection points (pieces of archetype CableRule::point: not made in the world,
// the line's maker puts a box at the one reached), or of its sides when it has none. Buildings pass the power on.
#pragma once
#include "world.h"
#include <functional>
#include <string>
#include <vector>

constexpr double POWER_NEAR = 3, POWER_JOIN = 1;
constexpr double POWER_OUT = 1.5;  // m from a building's connection point, out of its wall, to the pole that reaches it
constexpr double CABLE_CLEAR = 3;  // m: the wire never lower over the ground (owner, 17/12/2026: near the player's head on a steep hill)
using GroundAt = std::function<double(double x, double z)>;

// The buildings of each network that has at least one line, in map order; and the network of each fence (-1: not a line);
// the pieces of cables{ poles } standing in its lines (lamp posts), in map order.
struct PowerGrid {
    std::vector<std::vector<std::string>> nets, poles;
    std::vector<int> line;
    int of(const std::string& building) const;  // its network, -1 = none
};
PowerGrid power_grid(const std::vector<Placement>& placed, const std::vector<Fence>& fences, const CableRule& rule);
inline std::vector<std::vector<std::string>> power_networks(const std::vector<Placement>& placed, const std::vector<Fence>& fences, const CableRule& rule) {
    return power_grid(placed, fences, rule).nets;
}
// The piece of cables{ poles } a line's point at x, z stands on (within POWER_JOIN), or none.
const Placement* power_pole(const std::vector<Placement>& placed, const CableRule& rule, double x, double z);
// Where a line's wire hangs at its point x, z: a pole's top (height - 0.3 over the ground) or the lamp post's standing there.
double cable_top(const std::vector<Placement>& placed, const CableRule& rule, double height, double x, double z, const GroundAt& ground);
// The wire's lowest height over the ground between two points of a line (straight, sampled every metre).
double cable_clear(const std::vector<Placement>& placed, const CableRule& rule, double height, const FencePoint& a, const FencePoint& b, const GroundAt& ground);
// Is a pole at x, z on that building (its pieces)?
bool power_touches(const std::vector<const Placement*>& pieces, const CableRule& rule, double x, double z);
// Where the pole of a connection point stands: 'out' m from it, straight out of its wall (its thin side, away from the
// building's middle cx, cz).
FencePoint power_out(const Placement& point, double cx, double cz, double out);
// The building's connection points (none: empty).
std::vector<FencePoint> power_points(const std::vector<const Placement*>& pieces, const CableRule& rule);
