// Power lines (owner, 17/12/2026; docs/decisoes/predios-da-base.md): a building links to a source (cables{} of the level:
// the generator) by a cable on poles, seen from afar. A fence of kind "cable" with from/to: its first point beside 'from',
// its last beside 'to', poles every span m between, straight; the owner moves them in the Muros tool. The cable follows its
// buildings: renamed, moved or turned whole, deleted; a new building links to the nearest source.
#include "edits.h"
#include "edits_text.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace {

constexpr double OUT = 1.5;  // m from a building's side to its end pole

struct Box { double x0, x1, z0, z1; };

}  // namespace

namespace {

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

const Fence* Edits::cable_of(const std::string& group) const {
    for (const Fence& f : doc.fences)
        if (f.kind == "cable" && f.from == group) return &f;
    return nullptr;
}

std::vector<std::string> Edits::fed_by(const std::string& group) const {
    std::vector<std::string> all;
    for (const Fence& f : doc.fences)
        if (f.kind == "cable" && f.to == group && !f.from.empty()) all.push_back(f.from);
    return all;
}

void Edits::link(const std::string& from, const std::string& to) {
    std::string name;  // the old one's name stays
    for (const Fence& f : doc.fences)
        if (f.kind == "cable" && f.from == from) name = f.name;
    std::erase_if(doc.fences, [&](const Fence& f) { return f.kind == "cable" && f.from == from; });
    if (to.empty()) return;
    auto box = [&](const std::string& g) {
        const Bounds b = bounds(pieces_of(g));
        return Box{b.x0, b.x1, b.z0, b.z1};
    };
    const Box a = box(from), b = box(to);
    const double ax = (a.x0 + a.x1) / 2, az = (a.z0 + a.z1) / 2, bx = (b.x0 + b.x1) / 2, bz = (b.z0 + b.z1) / 2;
    const double length = std::hypot(bx - ax, bz - az), dx = length > 0 ? (bx - ax) / length : 1, dz = length > 0 ? (bz - az) / length : 0;
    auto leave = [&](const Box& k) {  // from the middle to its side along the line, and OUT more
        const double tx = std::fabs(dx) > 1e-6 ? (k.x1 - k.x0) / 2 / std::fabs(dx) : 1e9, tz = std::fabs(dz) > 1e-6 ? (k.z1 - k.z0) / 2 / std::fabs(dz) : 1e9;
        return std::min(tx, tz) + OUT;
    };
    const double s0 = leave(a), s1 = length - leave(b);
    std::vector<FencePoint> points{{ax + dx * s0, az + dz * s0}};
    if (s1 - s0 > 1) {
        std::vector<Box> others;  // a pole inside another building slides along the line
        for (const std::string& g : groups())
            if (g != from && g != to) others.push_back(box(g));
        auto inside = [&](double s) {
            const double x = ax + dx * s, z = az + dz * s;
            return std::any_of(others.begin(), others.end(), [&](const Box& k) { return x > k.x0 - 1 && x < k.x1 + 1 && z > k.z0 - 1 && z < k.z1 + 1; });
        };
        const int n = int(std::ceil((s1 - s0) / cable_rules.span));
        for (int i = 1; i < n; i++) {
            double s = s0 + (s1 - s0) * i / n;
            for (double step = 1; inside(s) && step < cable_rules.span / 2; step += 1)
                if (!inside(s - step)) s -= step;
                else if (!inside(s + step)) s += step;
            points.push_back({ax + dx * s, az + dz * s});
        }
        points.push_back({ax + dx * s1, az + dz * s1});
    }
    for (FencePoint& p : points) p.x = std::round(p.x * 100) / 100, p.z = std::round(p.z * 100) / 100;
    doc.fences.push_back(Fence{name.empty() ? next_fence() : name, "cable", cable_rules.height, false, points, {}, from, to});
}

std::string Edits::nearest_source(const std::string& group) const {
    const Bounds b = bounds(pieces_of(group));
    std::string best;
    double far = 1e18;
    for (const std::string& s : sources()) {
        const Bounds k = bounds(pieces_of(s));
        const double d = std::pow((k.x0 + k.x1 - b.x0 - b.x1) / 2, 2) + std::pow((k.z0 + k.z1 - b.z0 - b.z1) / 2, 2);
        if (d < far) best = s, far = d;
    }
    return best;
}

EditResult Edits::cable_command(const std::string& verb, std::istringstream& in) {
    EditResult r;
    if (cable_rules.to.empty()) return fail("esta fase nao tem cables{} (a que os predios se ligam)");
    if (verb == "cable_all") {
        int n = 0;
        for (const std::string& g : groups())
            if (!source(g) && !alone(g) && !cable_of(g) && !nearest_source(g).empty()) link(g, nearest_source(g)), n++;
        r.message = std::to_string(n) + " predios ligados";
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
    if (from.empty() || (b != "-" && to.empty())) return fail("cable @Predio @Gerador, ou cable @Predio - (sem energia)");
    if (source(from)) return fail(from + " e um dos que dao energia");
    if (!to.empty() && !source(to)) return fail(to + " nao da energia (cables{} da fase)");
    link(from, to);
    r.message = from + (to.empty() ? ": sem energia" : ": energia de " + to);
    return r;
}

void Edits::follow_cables(const std::string& verb, const Doc& before) {
    if (cable_rules.to.empty() && std::none_of(doc.fences.begin(), doc.fences.end(), [](const Fence& f) { return f.kind == "cable"; })) return;
    std::map<std::string, std::string> was, now;  // piece -> its building
    std::set<std::string> had, has;
    for (const Placement& p : before.placed)
        if (!p.group.empty()) was[p.name] = p.group, had.insert(p.group);
    for (const Placement& p : doc.placed)
        if (!p.group.empty()) now[p.name] = p.group, has.insert(p.group);
    // Gone: renamed (its pieces are in another now: renew, group) or no more.
    for (const std::string& g : had) {
        if (has.count(g)) continue;
        std::string next;
        for (const auto& [piece, of] : was)
            if (of == g)
                if (auto n = now.find(piece); n != now.end() && !had.count(n->second)) next = n->second;
        for (Fence& f : doc.fences) {
            if (f.kind != "cable") continue;
            if (f.from == g) f.from = next.empty() ? "-" : next;
            if (f.to == g) f.to = next.empty() ? "-" : next;
        }
    }
    std::erase_if(doc.fences, [](const Fence& f) { return f.kind == "cable" && (f.from == "-" || f.to == "-"); });  // its building is gone
    // Moved or turned whole: its end pole goes with it.
    if (verb == "shift" || verb == "spin") {
        std::map<std::string, const Placement*> old;
        for (const Placement& p : before.placed) old[p.name] = &p;
        for (const std::string& g : has) {
            const Placement* a = nullptr;
            const Placement* b = nullptr;
            for (const Placement& p : doc.placed)
                if (p.group == g)
                    if (auto o = old.find(p.name); o != old.end() && o->second->group == g) a = o->second, b = &p;
            if (!a || (a->x == b->x && a->z == b->z && a->yaw == b->yaw)) continue;
            auto carry = [&](FencePoint& q) {
                turn_about(b->yaw - a->yaw, a->x, a->z, q.x, q.z);
                q.x += b->x - a->x, q.z += b->z - a->z;
            };
            for (Fence& f : doc.fences) {
                if (f.kind != "cable" || f.points.empty()) continue;
                if (f.from == g) carry(f.points.front());
                if (f.to == g) carry(f.points.back());
            }
        }
    }
    // New (put down, copied): to the nearest source.
    if (verb == "place" || verb == "copy_set")
        for (const std::string& g : has)
            if (!had.count(g) && !source(g) && !alone(g) && !cable_of(g))
                if (const std::string to = nearest_source(g); !to.empty()) link(g, to);
}

// A cable drawn in the Muros tool: one end within NEAR m of a building, the other of a source, links them (the building's
// end first; its old cable goes). Else it links nothing (it stays, only seen).
std::string Edits::attach(const std::string& name) {
    constexpr double NEAR = 5;
    Fence* f = nullptr;
    for (Fence& k : doc.fences)
        if (k.name == name && k.kind == "cable") f = &k;
    if (!f || f->points.empty()) return "";
    auto near = [&](const FencePoint& p, bool want_source) {
        std::string best;
        double far = NEAR;
        for (const std::string& g : groups()) {
            if (source(g) != want_source) continue;
            const Bounds b = bounds(pieces_of(g));
            const double dx = std::max({b.x0 - p.x, 0.0, p.x - b.x1}), dz = std::max({b.z0 - p.z, 0.0, p.z - b.z1}), d = std::hypot(dx, dz);
            if (d < far) best = g, far = d;
        }
        return best;
    };
    f->from.clear(), f->to.clear();
    if (f->points.size() >= 2) {
        std::string from = near(f->points.front(), false), to = near(f->points.back(), true);
        if (from.empty() || to.empty()) {
            from = near(f->points.back(), false), to = near(f->points.front(), true);
            if (!from.empty() && !to.empty()) std::reverse(f->points.begin(), f->points.end());
        }
        if (!from.empty() && !to.empty()) f->from = from, f->to = to;
    }
    if (f->from.empty()) return "cabo solto: ponha uma ponta perto de um predio e a outra perto do gerador";
    const std::string from = f->from, to = f->to;
    std::erase_if(doc.fences, [&](const Fence& k) { return k.kind == "cable" && k.from == from && k.name != name; });
    return "cabo: " + from + " ligado a " + to;
}
