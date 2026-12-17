// Pieces that meet (owner, 17/12/2026: "snap no terreno e entre objetos"): a placed or dragged piece sticks to the
// faces of the pieces beside it, and B / End sits what is chosen down on what is under it. Several go as one: the
// piece with the least room under it touches (a floor sunk under the walls of a building on purpose stays sunk).
#include "editor.h"
#include "still_hit.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

constexpr double STICK = 0.3;   // m: closer than this to touching or lining up, it does
constexpr double NEAR = 15;     // m: pieces farther than this are not looked at
constexpr double PI = 3.14159265358979323846;

std::string fixed(double v) {
    char b[24];
    std::snprintf(b, sizeof b, "%.2f", v);
    return b;
}

// A piece's box on the ground: middle (world), half sides along its own x and z, turn, foot and top.
struct Footprint {
    double x = 0, z = 0, half_x = 0.5, half_z = 0.5, yaw = 0, low = 0, high = 1;
};

Footprint footprint(const Editor& e, const std::string& archetype, double x, double y, double z, double yaw, const double box[3]) {
    float middle[3] = {0, 0, 0}, half[3] = {float(box[0]), float(box[1]), float(box[2])};
    if (!e.extent || !e.extent(archetype, middle, half)) middle[0] = middle[1] = middle[2] = 0, half[0] = float(box[0]), half[2] = float(box[2]);
    const double a = yaw * PI / 180, c = std::cos(a), s = std::sin(a);  // local x -> (cos, -sin), local z -> (sin, cos)
    return {x + middle[0] * c + middle[2] * s, z - middle[0] * s + middle[2] * c, half[0], half[2], yaw, y, y + 2 * box[1]};
}

}  // namespace

void Editor::stick(const World& w, const std::string& archetype, float yaw, const double half[3], const std::string& ignore, float at[3]) const {
    const Footprint me = footprint(*this, archetype, at[0], at[1], at[2], yaw, half);
    double best[2] = {STICK, STICK}, move[2][2] = {{0, 0}, {0, 0}};  // per axis of the other piece: how far, and the move in x z
    for (const Placement& p : w.placed) {
        if (p.name == ignore || std::hypot(p.x - at[0], p.z - at[2]) > NEAR) continue;
        const double turn = std::fmod(std::fabs(double(yaw) - p.yaw), 180.0);
        const bool across = std::fabs(turn - 90) < 1;
        if (!across && std::min(turn, 180 - turn) > 1) continue;  // turned some other way: no faces to meet
        const Footprint o = footprint(*this, p.archetype, p.x, p.y, p.z, p.yaw, p.box);
        if (me.high <= o.low + 0.01 || o.high <= me.low + 0.01) continue;  // one over the other: land() does that
        const double a = o.yaw * PI / 180, c = std::cos(a), s = std::sin(a), dx = me.x - o.x, dz = me.z - o.z;
        const double u[2] = {c * dx - s * dz, s * dx + c * dz};  // my middle in its frame
        const double mine[2] = {across ? me.half_z : me.half_x, across ? me.half_x : me.half_z}, its[2] = {o.half_x, o.half_z};
        for (int k = 0; k < 2; k++) {
            const double side = std::fabs(u[1 - k]) - mine[1 - k] - its[1 - k];  // < 0: they overlap that way
            if (side > STICK) continue;  // not beside it
            for (int t = 0; t < 4; t++) {  // face to face (overlapping the other way), or lined up (next to it the other way)
                if (t >= 2 && side < -STICK) continue;
                const double target = t == 0 ? its[k] + mine[k] : t == 1 ? -its[k] - mine[k] : t == 2 ? its[k] - mine[k] : mine[k] - its[k];
                const double d = target - u[k];
                if (std::fabs(d) >= best[k]) continue;
                best[k] = std::fabs(d);
                move[k][0] = k == 0 ? c * d : s * d, move[k][1] = k == 0 ? -s * d : c * d;  // back to the world
            }
        }
    }
    for (int k = 0; k < 2; k++) at[0] += float(move[k][0]), at[2] += float(move[k][1]);
}

void Editor::settle(const World& w, std::vector<std::string>& out) const {
    auto holds = [&](const Placement& q, const Footprint& f, const std::vector<std::string>& set) {  // another of them stands on it
        const double a = f.yaw * PI / 180, c = std::cos(a), s = std::sin(a);
        for (const std::string& n : set)
            if (const Placement* r = edits.find(n); r && r != &q && std::fabs(r->y - f.high) < 0.05) {
                const double dx = r->x - f.x, dz = r->z - f.z;
                if (std::fabs(c * dx - s * dz) < f.half_x + 0.05 && std::fabs(s * dx + c * dz) < f.half_z + 0.05) return true;
            }
        return false;
    };
    const std::vector<std::string> names = many() ? chosen : std::vector<std::string>{selected};
    double rise = -1e9;
    for (const std::string& n : names) {
        const Placement* p = edits.find(n);
        if (!p) continue;
        const Footprint f = footprint(*this, p->archetype, p->x, p->y, p->z, p->yaw, p->box);
        const double a = f.yaw * PI / 180, c = std::cos(a), s = std::sin(a);
        const double in_x = std::max(0.0, std::min(f.half_x - 0.1, f.half_x * 0.8)), in_z = std::max(0.0, std::min(f.half_z - 0.1, f.half_z * 0.8));
        // On things: the highest holds it (a crate half over a table's edge). On the ground: the lowest, as the grid
        // does (on a slope a little into the ground, never in the air). Inside its edges: a neighbor touching it does not count.
        double thing = -1e9, ground = 1e9;
        for (int i = -1; i <= 1; i++)
            for (int j = -1; j <= 1; j++) {
                const double x = f.x + c * i * in_x + s * j * in_z, z = f.z - s * i * in_x + c * j * in_z;
                const double soil = ground_at(w, float(x), float(z));
                const Hit h = still_hit(w, {x, std::max(f.high, soil + 0.5) + 0.05, z}, {x, soil - 1, z}, names);
                if (h.object) thing = std::max(thing, h.at.y);
                ground = std::min(ground, std::max(soil, h.any && !h.object ? h.at.y : soil));  // a sidewalk over the soil
            }
        const double top = std::max(thing, ground);
        const double need = top - p->y;
        if (need > 0 && many() && holds(*p, f, names)) continue;  // a floor sunk on purpose under the walls stays so
        rise = std::max(rise, need);
    }
    if (rise < -1e8 || std::fabs(rise) < 0.005) return;
    if (!many()) {
        const Placement* p = edits.find(selected);
        out.push_back("move " + selected + " " + fixed(p->x) + " " + fixed(p->y + rise) + " " + fixed(p->z));
    } else {
        out.push_back("shift " + edits.set_text(chosen) + " 0 " + fixed(rise) + " 0");
    }
}
