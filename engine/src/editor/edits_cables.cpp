// The power network in the editor (owner, 17/12/2026; docs/decisoes/predios-da-base.md; what is joined: power_grid.h).
// Lines of poles (fences of kind "cable"), drawn in the Muros tool from any pole, or made here: from a building to the
// nearest pole of a generator's network, poles every span m, straight, none near a road (rules: edits_cable_rules.cpp). A building moved or turned whole takes the poles at
// its connection along; a new one links to the nearest network.
#include "edits.h"
#include "edits_text.h"
#include "power_grid.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace {

constexpr double OUT = POWER_OUT;  // m from a building's side, or its connection point, to its pole

// Is the building one of these (its name, the ready-made one it came from, or that one's level family)?
bool one_of(const std::string& group, const std::string& ready, const std::map<std::string, std::pair<std::string, int>>& levels, const std::vector<std::string>& list) {
    const auto family = levels.find(ready);
    for (const std::string& t : list)
        if (t == ready || t == group || (family != levels.end() && family->second.first == t)) return true;
    return false;
}

}  // namespace

bool Edits::source(const std::string& group) const {
    return !cable_rules.to.empty() && !group.empty() && one_of(group, ready_made(group), levels, cable_rules.to);
}

bool Edits::alone(const std::string& group) const { return one_of(group, ready_made(group), levels, cable_rules.alone); }

std::vector<std::string> Edits::sources() const {
    std::vector<std::string> all;
    for (const std::string& g : groups())
        if (source(g)) all.push_back(g);
    return all;
}

std::vector<const Placement*> Edits::parts(const std::string& group) const {
    std::vector<const Placement*> all;
    for (const Placement& p : doc.placed)
        if (p.group == group) all.push_back(&p);
    return all;
}

const Fence* Edits::cable_of(const std::string& group) const {
    const auto mine = parts(group);
    for (const Fence& f : doc.fences)
        if (f.kind == "cable" && std::any_of(f.points.begin(), f.points.end(), [&](const FencePoint& p) { return power_touches(mine, cable_rules, p.x, p.z); }))
            return &f;
    return nullptr;
}

std::vector<std::string> Edits::network(const std::string& group) const {
    for (std::vector<std::string> net : power_networks(doc.placed, doc.fences, cable_rules))
        if (std::find(net.begin(), net.end(), group) != net.end()) return std::erase(net, group), net;
    return {};
}

PowerGrid Edits::power_nets() const { return power_grid(doc.placed, doc.fences, cable_rules); }

std::vector<std::string> Edits::powered_by(const std::string& group) const {
    std::vector<std::string> all;
    if (source(group)) all.push_back(group);
    for (const std::string& g : network(group))
        if (source(g)) all.push_back(g);
    return all;
}

std::string Edits::nearest_source(const std::string& group) const {  // the source whose network (or itself) is nearest
    const Bounds b = bounds(pieces_of(group));
    std::string best;
    double far = 1e18;
    for (const std::string& s : sources()) {
        std::vector<std::string> net = network(s);
        net.push_back(s);
        for (const std::string& o : net) {
            if (o == group) continue;
            const Bounds k = bounds(pieces_of(o));
            const double d = std::pow((k.x0 + k.x1 - b.x0 - b.x1) / 2, 2) + std::pow((k.z0 + k.z1 - b.z0 - b.z1) / 2, 2);
            if (d < far) best = s, far = d;
        }
    }
    return best;
}

void Edits::unlink(const std::string& group) {
    const auto mine = parts(group);
    std::erase_if(doc.fences, [&](const Fence& f) {
        return f.kind == "cable" && !f.points.empty() &&
               (power_touches(mine, cable_rules, f.points.front().x, f.points.front().z) || power_touches(mine, cable_rules, f.points.back().x, f.points.back().z));
    });
}

void Edits::link(const std::string& from, const std::string& to) {
    const Bounds a = bounds(pieces_of(from));
    const double ax = (a.x0 + a.x1) / 2, az = (a.z0 + a.z1) / 2;
    // Where a line ends at a building, coming from x, z: its connection point nearest to that, OUT m away from the
    // building's middle; with none, its side toward there, OUT m out.
    auto end_at = [&](const std::string& g, double x, double z) {
        const Bounds b = bounds(pieces_of(g));
        const double cx = (b.x0 + b.x1) / 2, cz = (b.z0 + b.z1) / 2;
        const Placement* best = nullptr;  // the nearest whose pole is clear of the roads (or the nearest)
        auto clear = [&](const Placement* p) { const FencePoint o = power_out(*p, cx, cz, OUT); return !near_road(o.x, o.z); };
        for (const Placement* p : parts(g))
            if (p->archetype == cable_rules.point &&
                (!best || (clear(p) && !clear(best)) || (clear(p) == clear(best) && std::hypot(p->x - x, p->z - z) < std::hypot(best->x - x, best->z - z))))
                best = p;
        if (best) return power_out(*best, cx, cz, OUT);
        double dx = x - cx, dz = z - cz;
        const double l = std::max(0.1, std::hypot(dx, dz));
        dx /= l, dz /= l;
        const double tx = std::fabs(dx) > 1e-6 ? (b.x1 - b.x0) / 2 / std::fabs(dx) : 1e9, tz = std::fabs(dz) > 1e-6 ? (b.z1 - b.z0) / 2 / std::fabs(dz) : 1e9;
        const double s = std::min(tx, tz) + OUT;
        return FencePoint{cx + dx * s, cz + dz * s};
    };
    // The target: the nearest pole of a line on to's network, or to itself.
    FencePoint target = end_at(to, ax, az);
    bool pole = false;
    const PowerGrid grid = power_grid(doc.placed, doc.fences, cable_rules);
    if (const int net = grid.of(to); net >= 0)
        for (size_t i = 0; i < doc.fences.size(); i++)
            if (grid.line[i] == net)
                for (const FencePoint& p : doc.fences[i].points)
                    if (std::hypot(p.x - ax, p.z - az) < std::hypot(target.x - ax, target.z - az)) target = p, pole = true;
    const FencePoint start = end_at(from, target.x, target.z);
    const double length = std::hypot(target.x - start.x, target.z - start.z);
    std::vector<FencePoint> points{start};
    if (length > 1) {
        const double dx = (target.x - start.x) / length, dz = (target.z - start.z) / length;
        struct Box { double x0, x1, z0, z1; };
        std::vector<Box> others;  // a pole inside another building slides along the line
        for (const std::string& g : groups())
            if (g != from && g != to) {
                const Bounds b = bounds(pieces_of(g));
                others.push_back({b.x0, b.x1, b.z0, b.z1});
            }
        auto inside = [&](double s) {  // or near a road
            const double x = start.x + dx * s, z = start.z + dz * s;
            return near_road(x, z) || in_ring(x, z) || on_wall(x, z) || std::any_of(others.begin(), others.end(), [&](const Box& k) { return x > k.x0 - 1 && x < k.x1 + 1 && z > k.z0 - 1 && z < k.z1 + 1; });
        };
        const int n = int(std::ceil(length / cable_rules.span));
        for (int i = 1; i < n; i++) {
            double s = length * i / n;
            for (double step = 1; inside(s) && step < cable_rules.span / 2; step += 1)
                if (!inside(s - step)) s -= step;
                else if (!inside(s + step)) s += step;
            points.push_back({start.x + dx * s, start.z + dz * s});
        }
        points.push_back(target);
    }
    over_hills(points);
    for (size_t i = 0; i < points.size(); i++)
        if (!pole || i + 1 < points.size()) points[i].x = std::round(points[i].x * 100) / 100, points[i].z = std::round(points[i].z * 100) / 100;
    doc.fences.push_back(Fence{next_fence(), "cable", cable_rules.height, false, points, {}});
}

EditResult Edits::cable_command(const std::string& verb, std::istringstream& in) {
    EditResult r;
    if (cable_rules.to.empty()) return fail("esta fase nao tem cables{} (rede de energia)");
    if (verb == "cable_all") {
        int n = 0;
        for (const std::string& g : groups())
            if (!source(g) && !alone(g) && powered_by(g).empty())
                if (const std::string s = nearest_source(g); !s.empty() && try_link(g, s)) n++;
        r.message = std::to_string(n) + " predios ligados";
        return r;
    }
    if (verb == "cable_branch") {  // a new line from pole i of a line, to x z
        std::string name;
        std::vector<double> v;
        in >> name;
        const Fence* f = fence(name);
        if (!f || f->kind != "cable" || !numbers(in, 3, v) || v[0] < 0 || v[0] >= double(f->points.size())) return fail("cable_branch <cabo> <poste> <x> <z>");
        const FencePoint at = f->points[size_t(v[0])];
        const double height = f->height;
        r.fence = next_fence(), r.fence_point = 1;
        doc.fences.push_back(Fence{r.fence, "cable", height, false, {at, {v[1], v[2]}}, {}});
        r.message = "fio novo saindo do poste";
        return r;
    }
    std::string a, b;
    in >> a >> b;
    auto group = [&](const std::string& word) {
        for (const std::string& g : groups())
            if (set_text(pieces_of(g)) == word) return g;
        return std::string();
    };
    const std::string from = group(a), to = b == "-" ? "" : group(b);
    if (from.empty() || (b != "-" && to.empty())) return fail("cable @Predio @Gerador (liga na rede dele), ou cable @Predio - (tira os fios que chegam nele)");
    if (!to.empty() && !source(to)) return fail(to + " nao da energia (cables{} da fase)");
    unlink(from);  // one connection: a new one replaces it
    if (!to.empty()) link(from, to);
    r.message = from + (to.empty() ? ": sem fios" : ": na rede de " + to);
    return r;
}

void Edits::follow_cables(const std::string& verb, const Doc& before) {
    const bool lines = std::any_of(doc.fences.begin(), doc.fences.end(), [](const Fence& f) { return f.kind == "cable"; });
    std::set<std::string> had, has;
    for (const Placement& p : before.placed)
        if (!p.group.empty()) had.insert(p.group);
    for (const Placement& p : doc.placed)
        if (!p.group.empty()) has.insert(p.group);
    // Moved or turned whole: the poles at its connection go with it.
    if ((verb == "shift" || verb == "spin") && lines) {
        std::map<std::string, const Placement*> old;
        for (const Placement& p : before.placed) old[p.name] = &p;
        for (const std::string& g : has) {
            const Placement* a = nullptr;
            const Placement* b = nullptr;
            std::vector<const Placement*> was;
            for (const Placement& p : doc.placed)
                if (p.group == g)
                    if (auto o = old.find(p.name); o != old.end() && o->second->group == g) a = o->second, b = &p, was.push_back(o->second);
            if (!a || (a->x == b->x && a->z == b->z && a->yaw == b->yaw)) continue;
            for (Fence& f : doc.fences)
                if (f.kind == "cable")
                    for (FencePoint& q : f.points)
                        if (power_touches(was, cable_rules, q.x, q.z)) {
                            turn_about(b->yaw - a->yaw, a->x, a->z, q.x, q.z);
                            q.x += b->x - a->x, q.z += b->z - a->z;
                        }
        }
    }
    // A lamp post standing in a line (cables{ poles }) moved: the line's point there goes with it.
    if ((verb == "shift" || verb == "spin") && lines && !cable_rules.poles.empty()) {
        std::map<std::string, const Placement*> now;
        for (const Placement& p : doc.placed) now[p.name] = &p;
        for (const Placement& a : before.placed) {
            const auto b = now.find(a.name);
            if (b == now.end() || (a.x == b->second->x && a.z == b->second->z) ||
                std::find(cable_rules.poles.begin(), cable_rules.poles.end(), a.archetype) == cable_rules.poles.end())
                continue;
            for (Fence& f : doc.fences)
                if (f.kind == "cable")
                    for (FencePoint& q : f.points)
                        if (std::hypot(q.x - a.x, q.z - a.z) <= POWER_JOIN) q = {b->second->x, b->second->z};
        }
    }
    // Renewed (or a level swapped): a pole that reached it and reaches it no more goes to its nearest connection point
    // (the lines starting at that pole come along).
    if (verb == "renew" && lines) {
        std::map<std::string, std::vector<const Placement*>> was;
        for (const Placement& p : before.placed)
            if (!p.group.empty()) was[p.group].push_back(&p);
        auto middle = [&](const std::vector<const Placement*>& ps) {
            double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18;
            for (const Placement* p : ps) {
                const double r = std::max(p->box[0], p->box[2]);
                x0 = std::min(x0, p->x - r), x1 = std::max(x1, p->x + r), z0 = std::min(z0, p->z - r), z1 = std::max(z1, p->z + r);
            }
            return FencePoint{(x0 + x1) / 2, (z0 + z1) / 2};
        };
        for (const auto& [old, pieces] : was) {
            const FencePoint c = middle(pieces);
            std::string now;  // the building there now (a level of another size: its middle a little off)
            double off = 4;
            for (const std::string& g : has)
                if (const FencePoint d = middle(parts(g)); std::hypot(d.x - c.x, d.z - c.z) < off) now = g, off = std::hypot(d.x - c.x, d.z - c.z);
            if (now.empty()) continue;
            const auto mine = parts(now);
            for (Fence& f : doc.fences) {
                if (f.kind != "cable") continue;
                for (FencePoint& q : f.points) {
                    if (!power_touches(pieces, cable_rules, q.x, q.z) || power_touches(mine, cable_rules, q.x, q.z)) continue;
                    const Placement* best = nullptr;
                    for (const Placement* p : mine)
                        if (p->archetype == cable_rules.point && (!best || std::hypot(p->x - q.x, p->z - q.z) < std::hypot(best->x - q.x, best->z - q.z))) best = p;
                    if (!best) continue;
                    const FencePoint from = q, to = power_out(*best, c.x, c.z, OUT);
                    for (Fence& o : doc.fences)
                        if (o.kind == "cable")
                            for (FencePoint& k : o.points)
                                if (std::hypot(k.x - from.x, k.z - from.z) <= POWER_JOIN) k = {std::round(to.x * 100) / 100, std::round(to.z * 100) / 100};
                }
            }
        }
    }
    // New (put down, copied): to the nearest network.
    if ((verb == "place" || verb == "copy_set") && !cable_rules.to.empty())
        for (const std::string& g : has)
            if (!had.count(g) && !source(g) && !alone(g) && powered_by(g).empty())
                if (const std::string s = nearest_source(g); !s.empty()) try_link(g, s);
}

bool Edits::try_link(const std::string& from, const std::string& to) {
    const std::vector<Fence> was = doc.fences;
    link(from, to);
    if (cable_problem(was, doc.placed).empty()) return true;
    doc.fences = was;
    return false;
}
