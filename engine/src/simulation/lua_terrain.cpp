// Open world vocabulary: terrain{} and robot{} in the level; game.ground_height(x, z) in behaviors.
#include "lua_support.h"
#include <cmath>

namespace {

// terrain { seed = 7, size = 2048, chunk = 64, height = 60, load_radius = 256, focus = "player",
//           trees = 12, rocks = 6, color = { r, g, b }, flat_radius = 150, flat_blend = 120, flat_height = 30 }
int l_terrain(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "terrain{} so pode aparecer na fase (ao carregar)");
    luaL_checktype(L, 1, LUA_TTABLE);
    TerrainConfig& t = m.terrain;
    t.enabled = true;
    t.seed = uint64_t(field_num(L, "seed", double(t.seed)));
    t.size = field_num(L, "size", t.size);
    t.chunk = field_num(L, "chunk", t.chunk);
    t.height = field_num(L, "height", t.height);
    t.load_radius = field_num(L, "load_radius", t.load_radius);
    t.loads_per_step = int(field_num(L, "loads_per_step", t.loads_per_step));
    t.trees = field_num(L, "trees", t.trees);
    t.rocks = field_num(L, "rocks", t.rocks);
    t.focus = field_text(L, "focus");
    t.flat_radius = field_num(L, "flat_radius", t.flat_radius);
    t.flat_blend = field_num(L, "flat_blend", t.flat_blend);
    t.flat_height = field_num(L, "flat_height", t.flat_height);
    const std::string edge = field_text(L, "edge", "sea");
    if (edge != "sea" && edge != "hills") luaL_error(L, "terrain{}: edge = \"sea\" (ilha) ou \"hills\" (morros em volta)");
    t.hills_edge = edge == "hills", t.rim = field_num(L, "rim", t.rim);
    lua_getfield(L, 1, "flat_props"), t.flat_props = lua_toboolean(L, -1), lua_pop(L, 1);
    read_color(L, t.color);
    if (t.size <= 0 || t.chunk <= 0 || t.load_radius <= 0)
        luaL_error(L, "terrain{}: size, chunk e load_radius precisam ser maiores que zero");
    if (t.size / t.chunk > 256) luaL_error(L, "terrain{}: no maximo 256 pedacos por lado (aumente chunk)");
    return 0;
}

// game.ground_height(x, z) -> height of the generated ground there (nil without terrain{}).
int l_ground_height(lua_State* L) {
    World& m = world(L);
    if (!m.terrain.enabled) return 0;
    lua_pushnumber(L, terrain_height(m.terrain, luaL_checknumber(L, 1), luaL_checknumber(L, 2)));
    return 1;
}

// robot { object = "player", player = 1, route = { { 700, 0 }, { 700, 300 } }, reach = 3 }
// The route is walked when the robot is switched on (tests, or the window with --robot).
int l_robot(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "robot{} so pode aparecer na fase");
    luaL_checktype(L, 1, LUA_TTABLE);
    RobotConfig& r = m.robot;
    r = RobotConfig{};
    r.defined = true;
    r.object = field_text(L, "object");
    r.player = int(field_num(L, "player", 1));
    r.reach = field_num(L, "reach", r.reach);
    if (lua_getfield(L, 1, "route") != LUA_TTABLE) luaL_error(L, "robot{} precisa de route = { { x, z }, ... }");
    for (int i = 1; lua_rawgeti(L, -1, i) == LUA_TTABLE; i++) {
        lua_rawgeti(L, -1, 1), lua_rawgeti(L, -2, 2);
        r.route.push_back({luaL_checknumber(L, -2), luaL_checknumber(L, -1)});
        lua_pop(L, 3);
    }
    lua_pop(L, 2);
    if (r.object.empty() || r.route.empty()) luaL_error(L, "robot{} precisa de object e route");
    return 0;
}

}  // namespace

void install_terrain(lua_State* L) {
    lua_register(L, "terrain", l_terrain);
    lua_register(L, "robot", l_robot);
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_ground_height), lua_setfield(L, -2, "ground_height");
    lua_pop(L, 1);
}
