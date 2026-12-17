// Space vocabulary: navigation{} in the level; game.heading(), game.nearby(), game.in_beam() in behaviors.
#include "lua_support.h"
#include "detmath.h"
#include <cmath>

namespace {

// navigation { radius = 0.4, height = 1, step_height = 0.5, size = 30, cell = 0.2, x = 0, z = 0, fit = 0 }
int l_navigation(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "navigation{} so pode aparecer na fase (ao carregar)");
    if (lua_isnoneornil(L, 1)) lua_newtable(L);
    luaL_checktype(L, 1, LUA_TTABLE);
    NavConfig& c = m.nav_config;
    c.enabled = true;
    c.radius = field_num(L, "radius", c.radius);
    c.height = field_num(L, "height", c.height);
    c.step_height = field_num(L, "step_height", c.step_height);
    c.size = field_num(L, "size", c.size);
    c.cell = field_num(L, "cell", c.cell);
    c.x = field_num(L, "x", c.x);
    c.z = field_num(L, "z", c.z);
    c.fit = field_num(L, "fit", c.fit);
    if (c.radius <= 0 || c.height <= 0 || c.size <= 0 || c.cell <= 0 || c.step_height < 0)
        luaL_error(L, "navigation{}: raio, altura, tamanho e celula precisam ser maiores que zero");
    return 0;
}

// game.heading(self, x, y, z[, gates]) -> dx, dz, left (gates: true = also through shut ones, for who opens them): ground direction (unit) along the path to x, y, z and meters
// left. Arrived: 0, 0, 0. No path (or no navigation{}): nil.
int l_heading(lua_State* L) {
    World& m = world(L);
    Object& o = object_arg(L, 1);
    if (!m.navigation.ready()) luaL_error(L, "game.heading precisa de navigation{} na fase");
    Vector3 target{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    Vector3 here = m.physics.position(o.body);
    std::vector<Vector3> pts = m.navigation.path(here, target, lua_toboolean(L, 5));
    if (pts.empty()) return 0;
    // Ground distance from where the object is (the first point is the ground under it)
    auto planar = [](Vector3 a, Vector3 b) { return std::sqrt((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z)); };
    constexpr double NEAR_ENOUGH = 0.1;
    size_t next_idx = 1;
    while (next_idx < pts.size() && planar(here, pts[next_idx]) < NEAR_ENOUGH) next_idx++;
    if (next_idx >= pts.size()) {
        lua_pushnumber(L, 0), lua_pushnumber(L, 0), lua_pushnumber(L, 0);
        return 3;
    }
    double remaining = planar(here, pts[next_idx]);
    for (size_t i = next_idx + 1; i < pts.size(); i++) remaining += planar(pts[i - 1], pts[i]);
    const double dist = planar(here, pts[next_idx]);
    lua_pushnumber(L, (pts[next_idx].x - here.x) / dist);
    lua_pushnumber(L, (pts[next_idx].z - here.z) / dist);
    lua_pushnumber(L, remaining);
    return 3;
}

// game.nearby(self, radius) -> objects (not self) with center within radius m, in fixed object order.
int l_nearby(lua_State* L) {
    World& m = world(L);
    Object& self = object_arg(L, 1);
    const double radius = luaL_checknumber(L, 2);
    const Vector3 a = m.physics.position(self.body);
    lua_newtable(L);
    lua_Integer n = 0;
    for (size_t i = 0; i < m.state.objects.size(); i++) {
        const Object& o = m.state.objects[i];
        if (&o == &self) continue;
        const Vector3 b = m.physics.position(o.body);
        const double dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
        if (dx * dx + dy * dy + dz * dz <= radius * radius) lua_pushinteger(L, lua_Integer(i + 1)), lua_rawseti(L, -2, ++n);
    }
    return 1;
}

// game.in_beam(self) -> true if the beacon{} beam is on the object this step.
// Changes the match, so uses own math (same everywhere), not the drawing math.
// Counts the bright core, not the faded edge. Ignores fuel.
int l_in_beam(lua_State* L) {
    World& m = world(L);
    Object& o = object_arg(L, 1);
    const Beacon& f = m.beacon;
    bool inside = false;
    if (f.exists) {
        Vector3 origin = f.pos;
        for (const Object& x : m.state.objects)
            if (x.name == f.object) origin = m.physics.position(x.body);
        const Vector3 p = m.physics.position(o.body);
        const double dx = p.x - origin.x, dy = p.y - origin.y, dz = p.z - origin.z;
        const double dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        const double angle = double(m.state.step) * STEP_SECONDS * f.yaw, ci = mat::cos(f.tilt);
        const double cosang = (dx * mat::cos(angle) * ci + dy * mat::sin(f.tilt) + dz * mat::sin(angle) * ci) / dist;
        const double rim = mat::cos(f.aperture), core = rim + (1 - rim) * 0.35 * 0.5;  // 0.35: como no shader
        inside = dist > 0.001 && dist <= f.range && cosang >= core;
    }
    lua_pushboolean(L, inside);
    return 1;
}

}  // namespace

void install_navigation(lua_State* L) {
    lua_register(L, "navigation", l_navigation);
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_heading), lua_setfield(L, -2, "heading");
    lua_pushcfunction(L, l_nearby), lua_setfield(L, -2, "nearby");
    lua_pushcfunction(L, l_in_beam), lua_setfield(L, -2, "in_beam");
    lua_pop(L, 1);
}
