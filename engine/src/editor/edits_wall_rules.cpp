// Walls keep away from buildings (walls{}; owner, 17/12/2026): no wall, wood or wire fence within clear m of a building's
// footprint (but those that stand by the walls: guard posts, towers), and no building put or moved that near a wall. Only a
// new nearness is refused: older maps keep theirs.
#include "edits.h"
#include "fence.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <set>

namespace {

struct Box { double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; };

using Skip = std::function<bool(const std::string&)>;

std::map<std::string, Box> footprints(const std::vector<Placement>& placed, const Skip& skip) {
    std::map<std::string, Box> all;
    for (const Placement& p : placed) {
        if (p.group.empty() || skip(p.group)) continue;
        const double a = p.yaw * 3.14159265358979323846 / 180, c = std::fabs(std::cos(a)), s = std::fabs(std::sin(a));
        const double hx = c * p.box[0] + s * p.box[2], hz = s * p.box[0] + c * p.box[2];
        Box& b = all[p.group];
        b.x0 = std::min(b.x0, p.x - hx), b.x1 = std::max(b.x1, p.x + hx), b.z0 = std::min(b.z0, p.z - hz), b.z1 = std::max(b.z1, p.z + hz);
    }
    return all;
}

double away(const Box& b, double x, double z) { return std::hypot(std::max({b.x0 - x, 0.0, x - b.x1}), std::max({b.z0 - z, 0.0, z - b.z1})); }

bool near(const Box& b, const FencePoint& p, const FencePoint& q, double clear) {
    const int n = std::max(1, int(std::ceil(std::hypot(q.x - p.x, q.z - p.z) / 0.25)));
    for (int i = 0; i <= n; i++)
        if (away(b, p.x + (q.x - p.x) * i / n, p.z + (q.z - p.z) * i / n) < clear - 1e-6) return true;
    return false;
}

// The (wall, building) pairs nearer than clear.
std::set<std::pair<std::string, std::string>> close(const std::vector<Fence>& fences, const std::vector<Placement>& placed, double clear, const Skip& skip) {
    std::set<std::pair<std::string, std::string>> all;
    const auto boxes = footprints(placed, skip);
    for (const Fence& f : fences) {
        if (f.kind == "cable") continue;
        for (int i = 0; i < fence_stretches(f); i++) {
            const FencePoint &a = f.points[size_t(i)], &b = f.points[size_t(i + 1) % f.points.size()];
            for (const auto& [g, box] : boxes)
                if (near(box, a, b, clear)) all.insert({f.name, g});
        }
        if (f.points.size() == 1)
            for (const auto& [g, box] : boxes)
                if (away(box, f.points[0].x, f.points[0].z) < clear - 1e-6) all.insert({f.name, g});
    }
    return all;
}

}  // namespace

bool Edits::on_wall(double x, double z) const {
    constexpr double POLE_WALL = 1;  // m: a power pole no nearer a wall (owner, 17/12/2026: a guard post's landed on it)
    for (const Fence& f : doc.fences) {
        if (f.kind == "cable") continue;
        for (int i = 0; i < fence_stretches(f); i++) {
            const FencePoint &a = f.points[size_t(i)], &b = f.points[size_t(i + 1) % f.points.size()];
            const double dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
            const double t = l2 > 0 ? std::clamp(((x - a.x) * dx + (z - a.z) * dz) / l2, 0.0, 1.0) : 0;
            if (std::hypot(a.x + dx * t - x, a.z + dz * t - z) < POLE_WALL) return true;
        }
    }
    return false;
}

bool Edits::by_walls(const std::string& group) const {
    const std::string ready = ready_made(group);
    const auto family = levels.find(ready);
    for (const std::string& t : wall_rules.beside)
        if (t == group || t == ready || (family != levels.end() && family->second.first == t)) return true;
    return false;
}

std::string Edits::wall_problem(const std::vector<Fence>& was, const std::vector<Placement>& placed_was) const {
    if (wall_rules.clear <= 0) return "";
    const Skip skip = [&](const std::string& g) { return by_walls(g); };
    const auto before = close(was, placed_was, wall_rules.clear, skip);
    char m[16];
    std::snprintf(m, sizeof m, "%g", wall_rules.clear);
    for (const auto& pair : close(doc.fences, doc.placed, wall_rules.clear, skip))
        if (!before.count(pair)) return "muro a menos de " + std::string(m) + " m de " + pair.second + " (muros ficam longe dos prédios)";
    return "";
}

bool Edits::near_building(double x, double z) const {
    if (wall_rules.clear <= 0) return false;
    for (const auto& [g, box] : footprints(doc.placed, [&](const std::string& g) { return by_walls(g); }))
        if (away(box, x, z) < wall_rules.clear) return true;
    return false;
}
