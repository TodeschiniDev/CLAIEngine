// The rules of a power line in the editor (owner, 17/12/2026): every line reaches a generator, through poles or powered
// buildings; no pole within ROAD_CLEAR m of a road's edge (its sidewalk included; a lamp post of cables{ poles } may); a building takes power at one of its
// connection points only. A command that breaks one is refused (Edits::run puts the fences back).
#include "edits.h"
#include "power_grid.h"
#include "road.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace {

constexpr double ROAD_CLEAR = 1.5;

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

std::string Edits::pole_problem(double x, double z) const {
    if (near_road(x, z)) return "poste perto demais da estrada ou da calçada (no mínimo 1,5 m)";
    for (const std::string& g : groups())
        if (const Placement* s = power_spot(g, x, z)) {
            const auto on = plugged(g);
            if (!on.empty() && std::find(on.begin(), on.end(), s) == on.end()) return g + " já está ligado em outro lado (tire o fio de lá antes)";
        }
    return "";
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
        if (changed)
            for (const FencePoint& p : f.points)
                if (o == old.end() || std::none_of(o->second->points.begin(), o->second->points.end(), [&](const FencePoint& q) { return same(p, q); }))
                    if (near_road(p.x, p.z)) return "poste perto demais da estrada ou da calçada (no mínimo 1,5 m)";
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
