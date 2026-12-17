// The rules of a power line in the editor (owner, 17/12/2026): every line reaches a generator, through poles or powered
// buildings; no pole within ROAD_CLEAR m of a road's edge (its sidewalk included; a lamp post of cables{ poles } may); a building takes power at one of its
// connection points only; no pole inside a connection point's circle but at its spot (owner: it snapped there instead of
// to the pole); the wire at least CABLE_CLEAR m over the ground (a new stretch). A command that breaks one is refused (Edits::run puts the fences back).
#include "edits.h"
#include "power_grid.h"
#include "road.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace {

constexpr double ROAD_CLEAR = 1.5;
const char* const WALL = "poste em cima de um muro (no mínimo 1 m dele)";
const char* const RING = "poste dentro do círculo de uma caixa de ligação: só no ponto dela";

bool same(const FencePoint& a, const FencePoint& b) { return std::fabs(a.x - b.x) < 0.005 && std::fabs(a.z - b.z) < 0.005; }

}  // namespace

bool Edits::near_road(double x, double z) const {
    if (power_pole(doc.placed, cable_rules, x, z)) return false;  // a lamp post already standing there
    for (const Road& r : doc.roads) {
        double d = 1e9;
        if (r.points.size() >= 2) road_piece_near(r, x, z, d);
        if (d < r.width / 2 + road_sidewalk(r) + ROAD_CLEAR) return true;
    }
    return false;
}

const Placement* Edits::power_spot(const std::string& group, double x, double z) const {
    const Placement* best = nullptr;
    for (const Placement& p : doc.placed)
        if (p.group == group && p.archetype == cable_rules.point && std::hypot(p.x - x, p.z - z) <= POWER_NEAR)
            if (!best || std::hypot(p.x - x, p.z - z) < std::hypot(best->x - x, best->z - z)) best = &p;
    return best;
}

std::vector<const Placement*> Edits::plugged(const std::string& group) const {
    std::vector<const Placement*> all;
    for (const Fence& f : doc.fences)
        if (f.kind == "cable")
            for (const FencePoint& q : f.points)
                if (const Placement* s = power_spot(group, q.x, q.z); s && std::find(all.begin(), all.end(), s) == all.end()) all.push_back(s);
    return all;
}

bool Edits::in_ring(double x, double z) const {
    std::map<std::string, Bounds> of;
    for (const Placement& q : doc.placed) {
        if (q.group.empty() || q.archetype != cable_rules.point || std::hypot(q.x - x, q.z - z) > POWER_NEAR) continue;
        if (!of.count(q.group)) of[q.group] = bounds(pieces_of(q.group));
        const Bounds& b = of[q.group];
        const FencePoint spot = power_out(q, (b.x0 + b.x1) / 2, (b.z0 + b.z1) / 2, POWER_OUT);
        if (std::hypot(spot.x - x, spot.z - z) > 0.3) return true;
    }
    return false;
}

std::string Edits::pole_problem(double x, double z) const {
    if (near_road(x, z)) return "poste perto demais da estrada ou da calçada (no mínimo 1,5 m)";
    for (const std::string& g : groups())
        if (const Placement* s = power_spot(g, x, z)) {
            const auto on = plugged(g);
            if (!on.empty() && std::find(on.begin(), on.end(), s) == on.end()) return g + " já está ligado em outro lado (tire o fio de lá antes)";
        }
    if (in_ring(x, z)) return RING;
    if (on_wall(x, z)) return WALL;
    return "";
}

bool Edits::wire_low(const FencePoint& a, const FencePoint& b, double height) const {
    return ground && cable_clear(doc.placed, cable_rules, height, a, b, ground) < CABLE_CLEAR;
}

void Edits::over_hills(std::vector<FencePoint>& points) const {
    for (int tries = 0; tries < 16 && ground; tries++) {
        size_t bad = 0;
        while (bad + 1 < points.size() && !wire_low(points[bad], points[bad + 1], cable_rules.height)) bad++;
        if (bad + 1 >= points.size()) return;
        const FencePoint a = points[bad], b = points[bad + 1];
        FencePoint top = a;
        double best = -1e9;
        for (int k = 1; k < 20; k++) {
            const FencePoint q{a.x + (b.x - a.x) * k / 20, a.z + (b.z - a.z) * k / 20};
            if (const double g = ground(q.x, q.z); g > best && !near_road(q.x, q.z)) best = g, top = q;
        }
        if (best < -1e8) return;
        points.insert(points.begin() + long(bad) + 1, top);
    }
}

bool Edits::pole_powered(double x, double z) const {
    std::vector<Fence> fences = doc.fences;
    fences.push_back(Fence{"_try", "cable", cable_rules.height, false, {{x, z}}, {}});
    const PowerGrid grid = power_grid(doc.placed, fences, cable_rules);
    const int net = grid.line.back();
    return net >= 0 && std::any_of(grid.nets[size_t(net)].begin(), grid.nets[size_t(net)].end(), [&](const std::string& g) { return source(g); });
}

std::string Edits::cable_problem(const std::vector<Fence>& was, const std::vector<Placement>& placed_was) const {
    if (cable_rules.to.empty()) return "";
    auto lit = [&](const std::vector<Placement>& placed, const std::vector<Fence>& fences) {
        const PowerGrid grid = power_grid(placed, fences, cable_rules);
        std::map<std::string, bool> on;
        for (size_t i = 0; i < fences.size(); i++)
            if (fences[i].kind == "cable")
                on[fences[i].name] = grid.line[i] >= 0 &&
                                     std::any_of(grid.nets[size_t(grid.line[i])].begin(), grid.nets[size_t(grid.line[i])].end(), [&](const std::string& g) { return source(g); });
        return on;
    };
    const auto before = lit(placed_was, was), now = lit(doc.placed, doc.fences);
    std::map<std::string, const Fence*> old;
    for (const Fence& f : was) old[f.name] = &f;
    for (const Fence& f : doc.fences) {
        if (f.kind != "cable") continue;
        const auto o = old.find(f.name);
        const bool changed = o == old.end() || o->second->points != f.points;
        if (changed && !now.at(f.name)) return "o fio tem que sair de um poste ou prédio ligado ao gerador";
        if (!changed && before.count(f.name) && before.at(f.name) && !now.at(f.name)) return "assim o fio " + f.name + " fica solto do gerador: apague ele antes";
        if (!changed) continue;
        auto fresh = [&](const FencePoint& p) {
            return o == old.end() || std::none_of(o->second->points.begin(), o->second->points.end(), [&](const FencePoint& q) { return same(p, q); });
        };
        for (const FencePoint& p : f.points)
            if (fresh(p) && near_road(p.x, p.z)) return "poste perto demais da estrada ou da calçada (no mínimo 1,5 m)";
            else if (fresh(p) && in_ring(p.x, p.z)) return RING;
            else if (fresh(p) && on_wall(p.x, p.z)) return WALL;
        for (size_t i = 0; i + 1 < f.points.size(); i++)  // a stretch with a new end: its wire clear of the ground
            if ((fresh(f.points[i]) || fresh(f.points[i + 1])) && wire_low(f.points[i], f.points[i + 1], f.height))
                return "o fio passaria a menos de 3 m do chão (morro no meio): ponha um poste no alto";
    }
    // Two connection points of one building reached (and not before): a building takes power at one.
    auto points_of = [&](const std::vector<Placement>& placed, const std::vector<Fence>& fences) {
        std::map<std::string, std::set<std::string>> at;  // building -> its points reached
        for (const Fence& f : fences)
            if (f.kind == "cable")
                for (const FencePoint& q : f.points) {
                    std::map<std::string, const Placement*> best;
                    for (const Placement& p : placed)
                        if (!p.group.empty() && p.archetype == cable_rules.point && std::hypot(p.x - q.x, p.z - q.z) <= POWER_NEAR)
                            if (auto& b = best[p.group]; !b || std::hypot(p.x - q.x, p.z - q.z) < std::hypot(b->x - q.x, b->z - q.z)) b = &p;
                    for (const auto& [g, p] : best) at[g].insert(p->name);
                }
        return at;
    };
    auto had = points_of(placed_was, was);
    for (const auto& [g, points] : points_of(doc.placed, doc.fences))
        if (points.size() > 1 && had[g].size() < points.size()) return g + " já está ligado em outro lado (tire o fio de lá antes)";
    return "";
}
