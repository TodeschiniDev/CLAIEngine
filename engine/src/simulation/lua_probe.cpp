// Feeling the world around a character, for actions that depend on what is there (climbing over a barrier,
// through a window), and changing a piece (a window broken): game.ray(), game.solid() and game.swap() in behaviors.
#include "editing.h"
#include "lua_support.h"
#include <algorithm>
#include <cstdio>

namespace {

// game.ray(self, x1, y1, z1, x2, y2, z2): the first thing between the two points (not self). Returns the fraction
// of the way (0 to 1), the thing's name and its archetype ("" when it has none, like the ground); nil if nothing.
int l_ray(lua_State* L) {
    World& m = world(L);
    const Object& self = object_arg(L, 1);
    const Vector3 from{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    const Vector3 to{luaL_checknumber(L, 5), luaL_checknumber(L, 6), luaL_checknumber(L, 7)};
    uint32_t body = PhysicsWorld::NO_BODY;
    const double f = m.physics.raycast(from, to, &body, self.body);
    if (f < 0) return lua_pushnil(L), 1;
    lua_pushnumber(L, f);
    for (const Object& o : m.state.objects)
        if (o.body == body) return lua_pushstring(L, o.name.c_str()), lua_pushstring(L, o.archetype.c_str()), 3;
    return lua_pushstring(L, ""), lua_pushstring(L, ""), 3;
}

// game.solid(self, false): self goes through everything (game.place moves it each step); true: solid again.
int l_solid(lua_State* L) {
    world(L).physics.set_solid(object_arg(L, 1).body, lua_toboolean(L, 2));
    return 0;
}

// game.swap(piece, "city/SM_Wall_Ext_Window_Concrete_Broken"): the piece becomes another archetype (its model and
// collision), in the match only (placed.lua stays). false when that archetype is not known: not in the level and,
// for a kit piece, no collision file yet (placed once in the editor, which makes it).
int l_swap(lua_State* L) {
    World& m = world(L);
    Object& o = object_arg(L, 1);
    const std::string archetype = luaL_checkstring(L, 2);
    // Known to the level, or a kit piece whose collision the editor already made (its model exists).
    Archetype kit;
    const bool known = m.archetypes.count(archetype) || (kit_archetype(m, archetype, kit) && collision_for(m, archetype));
    if (o.movable || !known || !ensure_archetype(m, archetype)) return lua_pushboolean(L, false), 1;
    o.archetype = archetype;
    m.physics.remove_body(o.body);
    create_body(m, o, o.body);
    return lua_pushboolean(L, true), 1;
}

// game.aim(player): while that player aims (controls{ aim = true }), the line through the middle of the screen: the
// eye x, y, z, the direction x, y, z (length 1), and whether the trigger is held. nil when not aiming.
int l_aim(lua_State* L) {
    const lua_Integer player = luaL_checkinteger(L, 1);
    for (const InputEntry& e : world(L).state.inputs) {
        double v[6];
        int trigger = 0;
        if (e.player != player || std::sscanf(e.command.c_str(), "aim %lf %lf %lf %lf %lf %lf %d", v, v + 1, v + 2, v + 3, v + 4, v + 5, &trigger) != 7) continue;
        for (double x : v) lua_pushnumber(L, x);
        return lua_pushboolean(L, trigger), 7;
    }
    return lua_pushnil(L), 1;
}

// game.toss(player) -> ex, ey, ez, dx, dy, dz, lift while the player holds the throw (G / LB): the camera's eye,
// where it looks, the arc's height 0 to 1; nil otherwise. Letting go sends the command "throw".
int l_toss(lua_State* L) {
    const lua_Integer player = luaL_checkinteger(L, 1);
    for (const InputEntry& e : world(L).state.inputs) {
        double v[7];
        if (e.player != player || std::sscanf(e.command.c_str(), "toss %lf %lf %lf %lf %lf %lf %lf", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6) != 7) continue;
        for (double x : v) lua_pushnumber(L, x);
        return 7;
    }
    return lua_pushnil(L), 1;
}

// game.trace(x1, y1, z1, x2, y2, z2, seconds, thickness, r, g, b [, object [, light]]): a shot's streak, a spark. Picture only.
// object: leaves from the tip of what it holds, as drawn (the gun's muzzle), not from x1, y1, z1. light: also lights
// what is around, up to that many meters.
int l_trace(lua_State* L) {
    World& m = world(L);
    std::erase_if(m.traces, [&](const Trace& t) { return t.until <= m.state.step || t.born > m.state.step; });
    Trace t;
    t.from = {luaL_checknumber(L, 1), luaL_checknumber(L, 2), luaL_checknumber(L, 3)};
    t.to = {luaL_checknumber(L, 4), luaL_checknumber(L, 5), luaL_checknumber(L, 6)};
    t.born = m.state.step, t.until = t.born + uint64_t(std::max(1.0, luaL_checknumber(L, 7) / STEP_SECONDS)) + 1;
    t.size = float(luaL_checknumber(L, 8));
    for (int i = 0; i < 3; i++) t.color[i] = float(luaL_checknumber(L, 9 + i));
    if (!lua_isnoneornil(L, 12)) t.holder = object_arg(L, 12).name;
    t.light = float(luaL_optnumber(L, 13, 0));
    if (m.traces.size() < 200) m.traces.push_back(t);
    return 0;
}

// game.mark(x, y, z, dx, dy, dz): a bullet going that way (length 1) met something at x, y, z: a hole there, if it is
// a still thing. Picture only.
int l_mark(lua_State* L) {
    World& m = world(L);
    double v[6];
    for (int i = 0; i < 6; i++) v[i] = luaL_checknumber(L, i + 1);
    constexpr double NEAR = 0.15;
    Mark k;
    uint32_t body = PhysicsWorld::NO_BODY;
    if (!m.physics.surface({v[0] - v[3] * NEAR, v[1] - v[4] * NEAR, v[2] - v[5] * NEAR}, {v[0] + v[3] * NEAR, v[1] + v[4] * NEAR, v[2] + v[5] * NEAR}, k.at, k.normal, body)) return 0;
    for (const Object& o : m.state.objects)
        if (o.body == body) k.object = o.name, k.archetype = o.archetype;
    k.born = m.state.step;
    std::erase_if(m.marks, [&](const Mark& x) { return x.born > m.state.step; });  // the editor went back in time
    if (m.marks.size() >= 150) m.marks.erase(m.marks.begin());
    m.marks.push_back(k);
    return 0;
}

}  // namespace

void install_probe(lua_State* L) {
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_ray), lua_setfield(L, -2, "ray");
    lua_pushcfunction(L, l_aim), lua_setfield(L, -2, "aim");
    lua_pushcfunction(L, l_toss), lua_setfield(L, -2, "toss");
    lua_pushcfunction(L, l_trace), lua_setfield(L, -2, "trace");
    lua_pushcfunction(L, l_mark), lua_setfield(L, -2, "mark");
    lua_pushcfunction(L, l_solid), lua_setfield(L, -2, "solid");
    lua_pushcfunction(L, l_swap), lua_setfield(L, -2, "swap");
    lua_pop(L, 1);
}
