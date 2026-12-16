#include "gates.h"
#include "lua_support.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>

namespace {

constexpr double OVERLAP = 0.15, THICK = 0.12, ASIDE = 0.35;  // m: past each side of the gap; beside the middle of the wall and the 0.50 posts
double mm(double v) { return std::round(v * 1000) / 1000; }

const Gate* gate_arg(lua_State* L, Object*& leaf) {
    leaf = &object_arg(L, 1);
    for (const Gate& g : world(L).gates)
        if (g.leaf.name == leaf->name) return &g;
    luaL_error(L, "game.slide: '%s' nao e um portao", leaf->name.c_str());
    return nullptr;
}

// game.slide(gate) -> open (0 shut to 1), the way it opens x, z (length 1), how far it goes (m), its length (m).
// game.slide(gate, open): puts it there.
int l_slide(lua_State* L) {
    World& m = world(L);
    Object* leaf;
    const Gate* g = gate_arg(L, leaf);
    if (!lua_isnoneornil(L, 2)) {
        const double f = std::clamp(luaL_checknumber(L, 2), 0.0, 1.0);
        leaf->origin = {g->leaf.x + g->dx * g->travel * f, g->leaf.y + g->leaf.box[1], g->leaf.z + g->dz * g->travel * f};
        m.physics.slide(leaf->body, leaf->origin);
        return 0;
    }
    lua_pushnumber(L, gate_open(*g, *leaf)), lua_pushnumber(L, g->dx), lua_pushnumber(L, g->dz);
    return lua_pushnumber(L, g->travel), lua_pushnumber(L, 2 * g->leaf.box[0]), 5;
}

}  // namespace

Gate make_gate(const World& w, const std::string& name, double ax, double az, double dx, double dz, double yaw, double s0, double s1,
               double before, double after, double side, double height) {
    Gate g;
    const double s = (s0 + s1) / 2, nx = -dz * side, nz = dx * side, way = after >= before ? 1 : -1;
    double low = 1e9, high = -1e9;
    for (int i = 0; i <= 8; i++) {
        const double at = s0 + (s1 - s0) * i / 8, y = w.terrain.enabled ? terrain_height(w.terrain, ax + dx * at, az + dz * at) : 0;
        low = std::min(low, y), high = std::max(high, y);
    }
    Placement& p = g.leaf;
    p.name = name, p.archetype = GATE_LEAF, p.yaw = yaw;
    p.x = mm(ax + dx * s + nx * ASIDE), p.y = mm(low - 0.1), p.z = mm(az + dz * s + nz * ASIDE);
    p.box[0] = mm((s1 - s0) / 2 + OVERLAP), p.box[1] = mm((high + height - 0.1 - p.y) / 2), p.box[2] = THICK / 2;
    g.dx = dx * way, g.dz = dz * way, g.travel = mm(s1 - s0 + OVERLAP);
    g.x = ax + dx * s, g.z = az + dz * s, g.half = (s1 - s0) / 2 + OVERLAP;
    return g;
}

double gate_open(const Gate& g, const Object& leaf) {
    return std::clamp(((leaf.origin.x - g.leaf.x) * g.dx + (leaf.origin.z - g.leaf.z) * g.dz) / g.travel, 0.0, 1.0);
}

std::vector<NavZone> gate_zones(const World& w) {
    std::vector<NavZone> zones;
    for (const Gate& g : w.gates) {
        NavZone z;
        constexpr double DEEP = 0.6;  // half: the leaf and some ground on both sides
        for (int i = 0; i < 4; i++) {
            const double a = (i == 0 || i == 3 ? -1 : 1) * g.half, b = (i < 2 ? -1 : 1) * DEEP;
            z.x[i] = g.x + g.dx * a - g.dz * b, z.z[i] = g.z + g.dz * a + g.dx * b;
        }
        z.low = g.leaf.y - 1, z.high = g.leaf.y + 2 * g.leaf.box[1] + 1;
        zones.push_back(z);
    }
    return zones;
}

void sync_gates(World& w) {
    if (w.gates.empty() || !w.navigation.ready()) return;
    for (size_t i = 0; i < w.gates.size(); i++) {
        const Object* leaf = find_object(w, w.gates[i].leaf.name);
        w.navigation.shut(int(i), leaf && gate_open(w.gates[i], *leaf) < 0.9);
    }
}

void install_gates(lua_State* L) {
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_slide), lua_setfield(L, -2, "slide");
    lua_pop(L, 1);
}
