#include "power_grid.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>

std::vector<FencePoint> power_points(const std::vector<const Placement*>& pieces, const CableRule& rule) {
    std::vector<FencePoint> all;
    for (const Placement* p : pieces)
        if (p->archetype == rule.point) all.push_back({p->x, p->z});
    return all;
}

FencePoint power_out(const Placement& q, double cx, double cz, double out) {
    const double a = q.yaw * 3.14159265358979323846 / 180, c = std::cos(a), s = std::sin(a);
    double dx = q.box[0] <= q.box[2] ? c : s, dz = q.box[0] <= q.box[2] ? -s : c;  // its thin side's axis
    if (dx * (q.x - cx) + dz * (q.z - cz) < 0) dx = -dx, dz = -dz;
    return {q.x + dx * out, q.z + dz * out};
}

bool power_touches(const std::vector<const Placement*>& pieces, const CableRule& rule, double x, double z) {
    const std::vector<FencePoint> points = power_points(pieces, rule);
    if (!points.empty())
        return std::any_of(points.begin(), points.end(), [&](const FencePoint& p) { return std::hypot(p.x - x, p.z - z) <= POWER_NEAR; });
    for (const Placement* p : pieces) {  // no point: any of its pieces' sides
        const double a = p->yaw * 3.14159265358979323846 / 180, c = std::cos(a), s = std::sin(a), dx = x - p->x, dz = z - p->z;
        const double u = std::max(std::fabs(c * dx - s * dz) - p->box[0], 0.0), v = std::max(std::fabs(s * dx + c * dz) - p->box[2], 0.0);
        if (std::hypot(u, v) <= POWER_NEAR) return true;
    }
    return false;
}

const Placement* power_pole(const std::vector<Placement>& placed, const CableRule& rule, double x, double z) {
    const Placement* best = nullptr;
    if (rule.poles.empty()) return best;
    for (const Placement& p : placed)
        if (std::find(rule.poles.begin(), rule.poles.end(), p.archetype) != rule.poles.end() && std::hypot(p.x - x, p.z - z) <= POWER_JOIN)
            if (!best || std::hypot(p.x - x, p.z - z) < std::hypot(best->x - x, best->z - z)) best = &p;
    return best;
}

double cable_top(const std::vector<Placement>& placed, const CableRule& rule, double height, double x, double z, const GroundAt& ground) {
    if (const Placement* p = power_pole(placed, rule, x, z)) return p->y + 2 * p->box[1] - 0.15;
    return ground(x, z) + height - 0.3;
}

double cable_clear(const std::vector<Placement>& placed, const CableRule& rule, double height, const FencePoint& a, const FencePoint& b, const GroundAt& ground) {
    const double ya = cable_top(placed, rule, height, a.x, a.z, ground), yb = cable_top(placed, rule, height, b.x, b.z, ground);
    const int n = std::max(1, int(std::ceil(std::hypot(b.x - a.x, b.z - a.z))));
    double low = 1e9;
    for (int i = 1; i < n; i++) {
        const double t = double(i) / n;
        low = std::min(low, ya + (yb - ya) * t - ground(a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t));
    }
    return low;
}

int PowerGrid::of(const std::string& building) const {
    for (size_t i = 0; i < nets.size(); i++)
        if (std::find(nets[i].begin(), nets[i].end(), building) != nets[i].end()) return int(i);
    return -1;
}

PowerGrid power_grid(const std::vector<Placement>& placed, const std::vector<Fence>& fences, const CableRule& rule) {
    std::vector<const Fence*> lines;
    std::vector<size_t> index;  // of each line in fences
    for (size_t i = 0; i < fences.size(); i++)
        if (fences[i].kind == "cable" && !fences[i].points.empty()) lines.push_back(&fences[i]), index.push_back(i);
    std::vector<std::string> names;  // buildings, in map order
    std::map<std::string, std::vector<const Placement*>> of;
    for (const Placement& p : placed)
        if (!p.group.empty()) {
            if (!of.count(p.group)) names.push_back(p.group);
            of[p.group].push_back(&p);
        }
    const size_t n = lines.size();
    std::vector<size_t> up(n + names.size());
    std::iota(up.begin(), up.end(), 0);
    auto root = [&](size_t i) {
        while (up[i] != i) i = up[i] = up[up[i]];
        return i;
    };
    auto join = [&](size_t a, size_t b) { up[root(a)] = root(b); };
    for (size_t i = 0; i < n; i++)
        for (size_t j = i + 1; j < n; j++)
            for (const FencePoint& a : lines[i]->points)
                if (std::any_of(lines[j]->points.begin(), lines[j]->points.end(), [&](const FencePoint& b) { return std::hypot(a.x - b.x, a.z - b.z) <= POWER_JOIN; })) {
                    join(i, j);
                    break;
                }
    for (size_t b = 0; b < names.size(); b++)
        for (size_t i = 0; i < n; i++)
            if (std::any_of(lines[i]->points.begin(), lines[i]->points.end(), [&](const FencePoint& p) { return power_touches(of[names[b]], rule, p.x, p.z); }))
                join(n + b, i);
    std::map<size_t, int> number;  // root -> network
    PowerGrid g;
    g.line.assign(fences.size(), -1);
    for (size_t i = 0; i < n; i++) {
        auto [it, fresh] = number.insert({root(i), int(g.nets.size())});
        if (fresh) g.nets.emplace_back();
        g.line[index[i]] = it->second;
    }
    for (size_t b = 0; b < names.size(); b++)
        if (auto k = number.find(root(n + b)); k != number.end()) g.nets[size_t(k->second)].push_back(names[b]);
    g.poles.resize(g.nets.size());
    if (!rule.poles.empty())
        for (const Placement& p : placed) {
            if (std::find(rule.poles.begin(), rule.poles.end(), p.archetype) == rule.poles.end()) continue;
            for (size_t i = 0; i < n; i++)
                if (std::any_of(lines[i]->points.begin(), lines[i]->points.end(), [&](const FencePoint& q) { return std::hypot(q.x - p.x, q.z - p.z) <= POWER_JOIN; })) {
                    g.poles[size_t(g.line[index[i]])].push_back(p.name);
                    break;
                }
        }
    return g;
}
