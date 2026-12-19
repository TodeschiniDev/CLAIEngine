// Soldier vocabulary: patrols{} and indicator{} in the level; game.patrol() and game.sight() in behaviors.
#include "bush.h"
#include "lua_support.h"

namespace {

// patrols { archetype = "soldier", behavior = "soldier", height = 1.8, radius = 0.3 }
int l_patrols(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "patrols{} so pode aparecer na fase");
    luaL_checktype(L, 1, LUA_TTABLE);
    PatrolSoldier& s = m.patrol_soldier;
    s.defined = true;
    s.archetype = field_text(L, "archetype");
    s.behavior = field_text(L, "behavior");
    s.height = field_num(L, "height", s.height);
    s.radius = field_num(L, "radius", s.radius);
    if (s.behavior.empty()) luaL_error(L, "patrols{} precisa de behavior. Exemplo: patrols { behavior = \"soldier\" }");
    if (s.height <= 2 * s.radius || s.radius <= 0) luaL_error(L, "patrols{}: height precisa ser maior que 2 x radius");
    return 0;
}

// indicator { value = "alert", height = 0.5, colors = { [1] = { 1, 1, 0 }, [2] = { 1, 0, 0 } }, fill = "noticing" }
// fill (optional): a value 0 to 1 that sets the ball size (0 = none); an object without it shows the full ball.
int l_indicator(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "indicator{} so pode aparecer na fase");
    luaL_checktype(L, 1, LUA_TTABLE);
    Indicator d;
    d.value = field_text(L, "value");
    d.height = field_num(L, "height", d.height);
    d.fill = field_text(L, "fill");
    if (d.value.empty()) luaL_error(L, "indicator{} precisa de value. Exemplo: indicator { value = \"alert\", colors = { [1] = { 1, 0, 0 } } }");
    if (lua_getfield(L, 1, "colors") != LUA_TTABLE) luaL_error(L, "indicator{} precisa de colors = { [1] = { r, g, b }, ... }");
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        if (!lua_isinteger(L, -2) || !lua_istable(L, -1)) luaL_error(L, "indicator{}: colors = { [numero] = { r, g, b } }");
        std::array<float, 3> c{};
        for (int i = 0; i < 3; i++) {
            lua_rawgeti(L, -1, i + 1);
            c[size_t(i)] = float(luaL_checknumber(L, -1));
            lua_pop(L, 1);
        }
        d.colors[int(lua_tointeger(L, -2))] = c;
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    m.indicators.push_back(d);
    return 0;
}

// game.patrol(self) -> { { x = , z = , wait = }, ... }: the route of the patrol named like the object (nil: none).
int l_patrol(lua_State* L) {
    World& m = world(L);
    const Object& o = object_arg(L, 1);
    for (const Patrol& p : m.patrols) {
        if (p.name != o.name) continue;
        lua_createtable(L, int(p.points.size()), 0);
        for (size_t i = 0; i < p.points.size(); i++) {
            lua_createtable(L, 0, 3);
            lua_pushnumber(L, p.points[i].x), lua_setfield(L, -2, "x");
            lua_pushnumber(L, p.points[i].z), lua_setfield(L, -2, "z");
            lua_pushnumber(L, p.points[i].wait), lua_setfield(L, -2, "wait");
            lua_rawseti(L, -2, lua_Integer(i + 1));
        }
        return 1;
    }
    return 0;
}

// game.sight(self, target, range, angle, dir_x, dir_z[, stature]) -> 0 to 1 (stature: the target's height counted, 1 = whole; crouching ~0.5): how much of 'target' self sees (head and chest),
// inside 'range' meters and 'angle' degrees each side of (dir_x, dir_z), with nothing in between.
int l_sight(lua_State* L) {
    World& m = world(L);
    const Object& a = object_arg(L, 1);
    const Object& b = object_arg(L, 2);
    const size_t ia = size_t(&a - m.state.objects.data()), ib = size_t(&b - m.state.objects.data());
    lua_pushnumber(L, sight(m, ia, ib, luaL_checknumber(L, 3), luaL_checknumber(L, 4), luaL_checknumber(L, 5), luaL_checknumber(L, 6),
                             luaL_optnumber(L, 7, 1)));
    return 1;
}

// game.tall_grass(x, y, z[, x2, y2, z2]) -> meters of tall grass between the two points (one point: is it inside, true or false).
int l_tall_grass(lua_State* L) {
    const Vector3 a{luaL_checknumber(L, 1), luaL_checknumber(L, 2), luaL_checknumber(L, 3)};
    if (lua_isnoneornil(L, 4)) return lua_pushboolean(L, bush_between(world(L), {a.x, a.y - 0.01, a.z}, {a.x, a.y + 0.01, a.z}) > 0), 1;
    return lua_pushnumber(L, bush_between(world(L), a, {luaL_checknumber(L, 4), luaL_checknumber(L, 5), luaL_checknumber(L, 6)})), 1;
}

}  // namespace

void install_patrol(lua_State* L) {
    lua_register(L, "patrols", l_patrols);
    lua_register(L, "indicator", l_indicator);
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_patrol), lua_setfield(L, -2, "patrol");
    lua_pushcfunction(L, l_sight), lua_setfield(L, -2, "sight");
    lua_pushcfunction(L, l_tall_grass), lua_setfield(L, -2, "tall_grass");
    lua_pop(L, 1);
}
