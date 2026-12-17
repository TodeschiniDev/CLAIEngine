// Power networks (cables{}; owner 17/12/2026, docs/decisoes/predios-da-base.md). Fences of kind "cable" are lines of poles;
// a pole within JOIN m of another line's pole joins the two (a line may start from any pole). A building is on a line when
// a pole stands within NEAR m of its connection point (a piece of archetype CableRule::point), or of its sides when it has
// none. Buildings pass the power on.
#pragma once
#include "world.h"
#include <string>
#include <vector>

constexpr double POWER_NEAR = 5, POWER_JOIN = 1;

// The buildings of each network that has at least one line, in map order; and the network of each fence (-1: not a line).
struct PowerGrid {
    std::vector<std::vector<std::string>> nets;
    std::vector<int> line;
    int of(const std::string& building) const;  // its network, -1 = none
};
PowerGrid power_grid(const std::vector<Placement>& placed, const std::vector<Fence>& fences, const CableRule& rule);
inline std::vector<std::vector<std::string>> power_networks(const std::vector<Placement>& placed, const std::vector<Fence>& fences, const CableRule& rule) {
    return power_grid(placed, fences, rule).nets;
}
// Is a pole at x, z on that building (its pieces)?
bool power_touches(const std::vector<const Placement*>& pieces, const CableRule& rule, double x, double z);
// The building's connection points (none: empty).
std::vector<FencePoint> power_points(const std::vector<const Placement*>& pieces, const CableRule& rule);
