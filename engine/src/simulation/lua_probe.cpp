// Feeling the world around a character, for actions that depend on what is there (climbing over a barrier,
// through a window): game.ray() and game.solid() in behaviors.
#include "lua_support.h"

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

}  // namespace

void install_probe(lua_State* L) {
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_ray), lua_setfield(L, -2, "ray");
    lua_pushcfunction(L, l_solid), lua_setfield(L, -2, "solid");
    lua_pop(L, 1);
}
