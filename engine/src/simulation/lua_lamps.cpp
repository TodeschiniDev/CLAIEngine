// daylight{} and lamp{} in the level; game.hour(), game.light(), game.lamp_hit() in behaviors.
#include "lamps.h"
#include "lua_support.h"
#include <algorithm>

namespace {

void number_or_tunable(lua_State* L, const char* field, double& value, std::string& name) {
    if (lua_getfield(L, 1, field) == LUA_TSTRING) name = lua_tostring(L, -1);
    else if (!lua_isnil(L, -1)) value = luaL_checknumber(L, -1);
    lua_pop(L, 1);
}

// daylight { hour = 22 | "HOUR", speed = 0 | "DAY_SPEED", bright = "BRIGHT" }: speed in minutes of the day per real minute
int l_daylight(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "daylight{} so pode aparecer na fase (ao carregar)");
    luaL_checktype(L, 1, LUA_TTABLE);
    Daylight& d = m.daylight;
    d.exists = true;
    number_or_tunable(L, "hour", d.hour, d.hour_tunable), number_or_tunable(L, "speed", d.speed, d.speed_tunable);
    d.bright = field_text(L, "bright");
    return 0;
}

// lamp { archetype = "city/SM_Light_StreetLamp" | behavior = "soldier", x, y, z (from its base), color, range, intensity,
//        angle (degrees each side), tilt (degrees down: 90), skip, bulb, night = true, off = "broken dark" (any set: out), on = "torch", turn = "facing" }
int l_lamp(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "lamp{} so pode aparecer na fase (ao carregar)");
    luaL_checktype(L, 1, LUA_TTABLE);
    LampRule r;
    r.archetype = field_text(L, "archetype"), r.behavior = field_text(L, "behavior");
    if (r.archetype.empty() == r.behavior.empty())
        luaL_error(L, "lamp{} precisa de archetype ou behavior. Exemplo: lamp { archetype = \"city/SM_Light_StreetLamp\", y = 4.8, range = 12 }");
    r.at = {field_num(L, "x", 0), field_num(L, "y", 0), field_num(L, "z", 0)};
    read_color(L, r.color);
    r.range = field_num(L, "range", r.range), r.intensity = field_num(L, "intensity", r.intensity);
    r.angle = field_num(L, "angle", r.angle), r.tilt = field_num(L, "tilt", r.tilt);
    r.skip = field_num(L, "skip", r.skip), r.bulb = field_num(L, "bulb", r.bulb);
    r.off = field_text(L, "off"), r.on = field_text(L, "on"), r.turn = field_text(L, "turn", r.turn);
    if (lua_getfield(L, 1, "night") != LUA_TNIL) r.night = lua_toboolean(L, -1);
    lua_pop(L, 1);
    if (r.range <= r.skip || r.skip <= 0) luaL_error(L, "lamp{}: range precisa ser maior que skip, e skip maior que 0");
    if (r.angle <= 0 || r.angle > 75) luaL_error(L, "lamp{}: angle vai de 0 a 75 graus para cada lado");
    m.lamps.push_back(r);
    return 0;
}

// game.hour(): 0 to 24, and whether the lamps are on.
int l_hour(lua_State* L) {
    const World& w = world(L);
    const double h = hour_now(w);
    return lua_pushnumber(L, h), lua_pushboolean(L, w.daylight.exists && sky_at(h).night), 2;
}

// game.light(o [, stature]): how well its head and chest are lit, 0 to 1. stature < 1: lower (crouched).
int l_light(lua_State* L) {
    const World& w = world(L);
    const Object& o = object_arg(L, 1);
    const double h = o.half_height * luaL_optnumber(L, 2, 1);
    const Vector3 p = w.physics.position(o.body);
    const double base = p.y - o.half_height;
    const double head = light_at(w, {p.x, base + h * 1.75, p.z}, &o), chest = light_at(w, {p.x, base + h, p.z}, &o);
    return lua_pushnumber(L, (head + chest) / 2), 1;
}

// game.lamp_hit(x1, y1, z1, x2, y2, z2, radius): the pieces whose lamp (broken or not) is that near the line of a
// bullet: a list of { name, x, y, z }. Models seldom have a solid bulb, so this does not ask the collision.
int l_lamp_hit(lua_State* L) {
    const World& w = world(L);
    double a[7];
    for (int i = 0; i < 7; i++) a[i] = luaL_checknumber(L, i + 1);
    const double way[3] = {a[3] - a[0], a[4] - a[1], a[5] - a[2]}, all = way[0] * way[0] + way[1] * way[1] + way[2] * way[2];
    lua_newtable(L);
    int n = 0;
    for (const Object& o : w.state.objects) {
        LitLamp l;
        if (!lamp_of(w, o, l)) continue;
        const double d[3] = {l.at.x - a[0], l.at.y - a[1], l.at.z - a[2]};
        const double t = all > 0 ? std::clamp((d[0] * way[0] + d[1] * way[1] + d[2] * way[2]) / all, 0.0, 1.0) : 0;
        const double x = d[0] - way[0] * t, y = d[1] - way[1] * t, z = d[2] - way[2] * t;
        if (x * x + y * y + z * z > a[6] * a[6]) continue;
        lua_newtable(L);
        lua_pushstring(L, o.name.c_str()), lua_setfield(L, -2, "name");
        lua_pushnumber(L, l.at.x), lua_setfield(L, -2, "x");
        lua_pushnumber(L, l.at.y), lua_setfield(L, -2, "y");
        lua_pushnumber(L, l.at.z), lua_setfield(L, -2, "z");
        lua_rawseti(L, -2, ++n);
    }
    return 1;
}

}  // namespace

void install_lamps(lua_State* L) {
    lua_register(L, "daylight", l_daylight);
    lua_register(L, "lamp", l_lamp);
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_hour), lua_setfield(L, -2, "hour");
    lua_pushcfunction(L, l_light), lua_setfield(L, -2, "light");
    lua_pushcfunction(L, l_lamp_hit), lua_setfield(L, -2, "lamp_hit");
    lua_pop(L, 1);
}
