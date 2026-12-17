#include "fence.h"
#include "detmath.h"
#include "editing.h"
#include "gates.h"
#include "power_grid.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace {

constexpr double PART = 2, LONGEST = 10, LEVEL = 0.04;  // ground looked at every PART m; level parts joined up to LONGEST
constexpr double FOOT = 0.3;                            // how deep a wall goes into the ground
constexpr double POLE = 0.26;                           // a power line's pole, side (m)
const char* const CABLE_POLE = "fence_cable_pole";

double mm(double v) { return std::round(v * 1000) / 1000; }  // the same text, file and physics everywhere

struct Maker {
    const Fence& f;
    const World& w;
    std::vector<Placement> pieces;
    std::vector<FenceSkin> skins;  // the models, when the level has a look for this kind
    const FenceLook *look = nullptr, *gate = nullptr;
    bool flip = false;             // the models' outside is +z: turned around when that is the inner side
    double first = 0, last = 0;    // the ground level of the run's first and last parts
    double ax = 0, az = 0, dx = 0, dz = 0, yaw = 0;  // the stretch: where it starts, its direction

    double ground(double s) const { return w.terrain.enabled ? terrain_height(w.terrain, ax + dx * s, az + dz * s) : 0; }
    // A box along the stretch from s0 to s1 m, between two heights.
    void box(double s0, double s1, double low, double high, double thick, const char* archetype = nullptr) {
        Placement p;
        p.name = f.name + "_" + std::to_string(pieces.size() + 1), p.archetype = archetype ? archetype : "fence_" + f.kind;
        const double s = (s0 + s1) / 2;
        p.x = mm(ax + dx * s), p.y = mm(low), p.z = mm(az + dz * s), p.yaw = yaw;
        p.box[0] = mm((s1 - s0) / 2), p.box[1] = mm((high - low) / 2), p.box[2] = thick / 2;
        pieces.push_back(p);
    }
    void skin(const std::string& archetype, double s, double long_, double y, double along, double up, bool turns = true) {
        if (archetype.empty()) return;
        FenceSkin k;
        const bool back = flip && turns;
        if (back) s += long_;
        k.archetype = archetype, k.piece = pieces.empty() ? "" : pieces.back().name;
        k.x = ax + dx * s, k.y = y, k.z = az + dz * s, k.yaw = yaw + (back ? 180 : 0), k.along = along, k.up = up;
        skins.push_back(k);
    }
    void skin_post(const std::string& archetype, double s, double y) {
        for (const FenceSkin& k : skins)
            if (k.archetype == archetype && std::fabs(k.x - ax - dx * s) < 0.05 && std::fabs(k.z - az - dz * s) < 0.05) return;
        skin(archetype, s, 0, y, 1, f.height / look->height, false);
    }
    void post(double s, double size, const char* archetype = nullptr) {
        const double x = mm(ax + dx * s), z = mm(az + dz * s), g = ground(s);
        for (const Placement& p : pieces)
            if (p.box[0] <= std::max(0.1, size / 2 + 0.01) && std::fabs(p.x - x) < 0.02 && std::fabs(p.z - z) < 0.02) return;  // a corner: the other stretch's
        box(s - size / 2, s + size / 2, g - FOOT, g + f.height + 0.06, size, archetype);
    }
    // A short wire from a pole's top down to a building's connection point near it (cables{ point }): seen = connected.
    std::vector<std::pair<double, double>> dropped;  // the poles that have theirs
    void drops(double s) {
        const double px = ax + dx * s, pz = az + dz * s, top = ground(s) + f.height - 0.3;
        for (const auto& [x, z] : dropped)
            if (std::fabs(x - px) < 0.02 && std::fabs(z - pz) < 0.02) return;
        dropped.push_back({px, pz});
        if (w.cables.point.empty()) return;
        for (const Placement& q : w.placed) {
            if (q.archetype != w.cables.point) continue;
            const double ex = q.x - px, ez = q.z - pz, length = std::hypot(ex, ez), end = q.y + q.box[1];
            if (length > POWER_NEAR || length < 0.05) continue;
            const double yaw = std::round(mat::acos(std::clamp(ex / length, -1.0, 1.0)) * 18000 / 3.14159265358979323846) / 100 * (ez > 0 ? -1 : 1);
            const int n = std::clamp(int(std::ceil(std::fabs(top - end) / 0.15)), 1, std::max(1, int(length / 0.2)));
            for (int i = 0; i < n; i++) {
                const double t = (i + 0.5) / n, h = top + (end - top) * t;
                Placement p;
                p.name = f.name + "_" + std::to_string(pieces.size() + 1), p.archetype = "fence_cable";
                p.x = mm(px + ex * t), p.y = mm(h - 0.03), p.z = mm(pz + ez * t), p.yaw = yaw;
                p.box[0] = mm(length / n / 2), p.box[1] = 0.03, p.box[2] = 0.03;
                pieces.push_back(p);
            }
        }
    }
    // A power line's stretch: a pole at each end, the wire straight from top to top (no sag yet), in level steps.
    void cable(double length) {
        post(0, POLE, CABLE_POLE), post(length, POLE, CABLE_POLE);
        drops(0), drops(length);
        const double a = ground(0) + f.height - 0.3, b = ground(length) + f.height - 0.3;
        const int n = std::clamp(int(std::ceil(std::fabs(b - a) / 0.15)), 1, std::max(1, int(length)));
        for (int i = 0; i < n; i++) {
            const double s0 = length * i / n, s1 = length * (i + 1) / n, h = a + (b - a) * (i + 0.5) / n;
            box(s0, s1, h - 0.03, h + 0.03, 0.06);
        }
    }
    void solid(double from, double to, double length) {  // no gap between these two
        const int n = std::max(1, int(std::lround((to - from) / PART)));  // the models stretch little
        const double part = (to - from) / n;
        for (int i = 0; i < n;) {
            const double s0 = from + part * i, g = ground(s0 + part / 2);
            double low = std::min(ground(s0), g);
            int k = i;
            for (;; k++) {
                low = std::min(low, ground(from + part * (k + 1)));
                if (k + 1 >= n || part * (k + 2 - i) > LONGEST || std::fabs(ground(from + part * (k + 1.5)) - g) > LEVEL) break;
            }
            const double s1 = from + part * (k + 1), top = g + f.height;
            if (f.kind == "wall") {
                const double half = 0.15;  // corners close
                box(s0 - (s0 < 0.01 ? half : 0), s1 + (s1 > length - 0.01 ? half : 0), low - FOOT, top, 2 * half);
            } else if (f.kind == "wood") {
                for (double at : {0.22, 0.55, 0.88}) box(s0, s1, g + f.height * at - 0.07, g + f.height * at + 0.07, 0.04);
            } else {
                const int lines = std::max(3, int(std::lround(f.height / 0.3)));
                for (int l = 1; l <= lines; l++) box(s0, s1, g + f.height * l / lines - 0.024, g + f.height * l / lines, 0.024);
            }
            if (look) {
                const double up = f.height / look->height;
                for (int j = i; j <= k; j++) {
                    skin(look->piece, from + part * j, part, g, part / look->length, up);
                    if (f.kind == "wall" && low < g - 0.6 * up) skin(look->piece, from + part * j, part, g - f.height, part / look->length, up);  // a steep step: more wall below
                }
                if (i == 0) first = g;
                last = g;
            }
            i = k + 1;
        }
        for (int i = 0; i <= n && f.kind != "wall"; i++) post(from + part * i, f.kind == "wood" ? 0.12 : 0.07);
    }
};

const float* color_of(const std::string& archetype) {
    static const float WALL[3] = {0.46f, 0.47f, 0.48f}, WOOD[3] = {0.42f, 0.30f, 0.18f}, WIRE[3] = {0.40f, 0.42f, 0.44f}, GATE[3] = {0.24f, 0.30f, 0.36f};
    static const float POLE_[3] = {0.36f, 0.27f, 0.18f}, CABLE[3] = {0.08f, 0.08f, 0.09f};
    if (archetype == GATE_LEAF) return GATE;
    if (archetype == CABLE_POLE) return POLE_;
    if (archetype == "fence_cable") return CABLE;
    return archetype == "fence_wall" ? WALL : archetype == "fence_wood" ? WOOD : WIRE;
}

// The two ends of a stretch.
const FencePoint& start_of(const Fence& f, int i) { return f.points[size_t(i)]; }
const FencePoint& end_of(const Fence& f, int i) { return f.points[size_t(i + 1) % f.points.size()]; }

}  // namespace

bool fence_kind(const std::string& kind) { return kind == "wall" || kind == "wood" || kind == "wire" || kind == "cable"; }

int fence_stretches(const Fence& f) {
    const int n = int(f.points.size());
    return n < 2 ? 0 : n - (f.closed && n > 2 ? 0 : 1);
}

double fence_length(const Fence& f, int i) {
    const FencePoint &a = start_of(f, i), &b = end_of(f, i);
    return std::sqrt((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z));
}

int fence_near(const Fence& f, double x, double z, double& along, double& away) {
    int best = -1;
    for (int i = 0; i < fence_stretches(f); i++) {
        const FencePoint &a = start_of(f, i), &b = end_of(f, i);
        const double dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
        const double t = l2 > 0 ? std::clamp(((x - a.x) * dx + (z - a.z) * dz) / l2, 0.0, 1.0) : 0;
        const double ex = a.x + dx * t - x, ez = a.z + dz * t - z, d = std::sqrt(ex * ex + ez * ez);
        if (best < 0 || d < away) best = i, along = t, away = d;
    }
    return best;
}

void keep_gaps(const Fence& before, Fence& next) {
    next.gaps.clear();
    for (FenceGap g : before.gaps) {
        const FencePoint &a = start_of(before, g.stretch), &b = end_of(before, g.stretch);
        double along = 0, away = 0;
        const int i = fence_near(next, a.x + (b.x - a.x) * g.along, a.z + (b.z - a.z) * g.along, along, away);
        if (i >= 0) g.stretch = i, g.along = along, next.gaps.push_back(g);
    }
}

std::vector<Placement> fence_pieces(const Fence& f, const World& w, std::vector<Gate>* gates, std::vector<FenceSkin>* skins) {
    Maker m{f, w, {}, {}};
    if (auto l = w.fence_looks.find(f.kind); l != w.fence_looks.end()) m.look = &l->second;
    if (auto l = w.fence_looks.find("gate"); l != w.fence_looks.end()) m.gate = &l->second;
    std::vector<Gate> leaves;
    double area = 0;  // which side is inside: there the leaves run
    for (size_t i = 0; i < f.points.size(); i++) {
        const FencePoint &a = f.points[i], &b = f.points[(i + 1) % f.points.size()];
        area += a.x * b.z - b.x * a.z;
    }
    m.flip = area >= 0;
    for (int i = 0; i < fence_stretches(f); i++) {
        const FencePoint &a = start_of(f, i), &b = end_of(f, i);
        const double length = fence_length(f, i);
        if (length < 0.05) continue;
        m.ax = a.x, m.az = a.z, m.dx = (b.x - a.x) / length, m.dz = (b.z - a.z) / length;
        m.yaw = std::round(mat::acos(std::clamp(m.dx, -1.0, 1.0)) * 18000 / 3.14159265358979323846) / 100 * (m.dz > 0 ? -1 : 1);
        if (f.kind == "cable") {
            m.cable(length);
            continue;
        }
        std::vector<std::pair<double, double>> open;
        for (const FenceGap& g : f.gaps)
            if (g.stretch == i) open.push_back({g.along * length - g.width / 2, g.along * length + g.width / 2});
        std::sort(open.begin(), open.end());
        auto run = [&](double s0, double s1) {
            m.solid(s0, s1, length);
            if (!m.look) return;
            auto end = [&](double s, bool starts, double y) {  // a gap beside it (a gate: its own post), or a point of the fence
                bool gap = false, gated = false;
                for (const FenceGap& g : f.gaps)
                    if (g.stretch == i && std::fabs(g.along * length + (starts ? 1 : -1) * g.width / 2 - s) < 0.01) gap = true, gated = gated || g.gate;
                if (gated && m.gate) m.skin_post(m.gate->post, s + (starts ? 0.25 : -0.25), y);
                else if (gap && f.kind == "wall") m.skin_post(m.look->post, s + (starts ? 0.2 : -0.2), y);
                else if (f.kind == "wall" || !starts) m.skin_post(m.look->post, s, y);
            };
            end(s0, true, m.first), end(s1, false, m.last);
        };
        double from = 0;
        for (const auto& [s0, s1] : open) {
            if (s0 - from > 0.1) run(from, s0);
            from = std::max(from, s1);
        }
        if (length - from > 0.1) run(from, length);
        for (size_t k = 0; k < f.gaps.size(); k++) {
            const FenceGap& g = f.gaps[k];
            if (g.stretch != i || !g.gate) continue;
            const double s0 = std::max(0.0, g.along * length - g.width / 2), s1 = std::min(length, g.along * length + g.width / 2);
            if (s1 - s0 < 0.5) continue;
            double before = s0, after = length - s1;
            for (const auto& [o0, o1] : open) {
                if (o1 <= s0) before = std::min(before, s0 - o1);
                if (o0 >= s1) after = std::min(after, o0 - s1);
            }
            leaves.push_back(make_gate(w, f.name + "_gate" + std::to_string(k), a.x, a.z, m.dx, m.dz, m.yaw, s0, s1, before, after, area < 0 ? -1 : 1, f.height));
        }
    }
    for (const Gate& g : leaves) {
        m.pieces.push_back(g.leaf);
        if (!m.gate) continue;
        // The leaf: from its start, along its own x; the rail under it, shut and open.
        const Placement& p = g.leaf;
        const double turn = p.yaw * 3.14159265358979323846 / 180, lx = mat::cos(turn), lz = -mat::sin(turn), half = p.box[0];
        const double with = lx * g.dx + lz * g.dz;  // 1: it opens toward its own x
        const double start = with > 0 ? -half : -half - g.travel;
        FenceSkin k;
        k.archetype = m.gate->piece, k.piece = p.name, k.leaf = true, k.yaw = p.yaw;
        k.y = p.y + 0.1, k.up = (2 * p.box[1] - 0.1) / m.gate->height;
        const int n = std::max(1, int(std::lround(2 * half / m.gate->length)));  // a wide gate: several side by side
        k.along = 2 * half / n / m.gate->length;
        for (int i = 0; i < n; i++) {
            const double at = -half + 2 * half * i / n;
            k.x = p.x + lx * at, k.z = p.z + lz * at;
            m.skins.push_back(k);
        }
        k.archetype = m.gate->rail, k.leaf = false, k.up = 1, k.along = (2 * half + g.travel) / (2 * m.gate->length);
        k.x = p.x + lx * start, k.z = p.z + lz * start;
        if (!k.archetype.empty()) m.skins.push_back(k);
    }
    if (skins) skins->insert(skins->end(), m.skins.begin(), m.skins.end());
    if (gates) gates->insert(gates->end(), leaves.begin(), leaves.end());
    return m.pieces;
}

void set_fences(World& w, const std::vector<Fence>& fences) {
    std::vector<Placement> next;
    std::vector<Gate> gates;
    std::vector<FenceSkin> skins;
    for (const Fence& f : fences) {
        const std::vector<Placement> p = fence_pieces(f, w, &gates, &skins);
        next.insert(next.end(), p.begin(), p.end());
    }
    auto make = [&](const Placement& p) {
        Object o = placed_object(w, p);
        if (p.archetype == GATE_LEAF && w.behaviors.count("gate")) o.behavior = "gate";
        if (!w.archetypes.count(p.archetype)) std::copy(color_of(p.archetype), color_of(p.archetype) + 3, o.color);
        return o;
    };
    if (w.loading) {
        for (const Placement& p : next) add_object(w, make(p));
    } else {
        std::map<std::string, const Placement*> old, now;
        for (const Placement& p : w.fence_pieces) old[p.name] = &p;
        for (const Placement& p : next) now[p.name] = &p;
        auto same = [](const std::map<std::string, const Placement*>& in, const Placement& p) {
            auto i = in.find(p.name);
            return i != in.end() && *i->second == p;
        };
        for (const Placement& p : w.fence_pieces)
            if (!same(now, p)) w.to_destroy.push_back(p.name);
        apply_requests(w);  // out first: a changed one comes back with the same name
        for (const Placement& p : next)
            if (!same(old, p)) w.to_create.push_back(make(p));
        apply_requests(w);
    }
    w.fences = std::vector<Fence>(fences), w.fence_pieces = next, w.gates = gates, w.fence_skins = skins;
    for (const FenceSkin& k : skins) ensure_archetype(w, k.archetype);
}

std::string read_fence(const std::string& points, const std::string& gaps, const std::string& gates, Fence& f) {
    if (!fence_kind(f.kind)) return "kind e wall, wood ou wire";
    if (f.height < 0.3 || f.height > (f.kind == "cable" ? 14 : 8)) return "height vai de 0.3 a 8 (cabo: 14)";
    std::istringstream a(points), b(gaps);
    for (FencePoint p; a >> p.x >> p.z;) f.points.push_back(p);
    for (FenceGap g; b >> g.stretch >> g.along >> g.width;) {
        if (g.stretch < 0 || g.stretch >= fence_stretches(f) || g.along < 0 || g.along > 1 || g.width <= 0) return "gaps: trecho, parte (0 a 1) e largura";
        f.gaps.push_back(g);
    }
    std::istringstream c(gates);
    for (int i; c >> i;) {
        if (i < 0 || i >= int(f.gaps.size())) return "gates = \"0 2\": numeros de vaos que existem";
        f.gaps[size_t(i)].gate = true;
    }
    if (f.points.empty() || !a.eof() || !b.eof()) return "points = \"x z x z ...\", gaps = \"trecho parte largura ...\"";
    return "";
}
