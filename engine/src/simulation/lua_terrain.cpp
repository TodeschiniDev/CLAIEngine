// Terrain vocabulary: terrain{} in the level; game.ground_height(x, z) in behaviors.
#include "lua_support.h"
#include <cmath>

namespace {

// terrain { seed = 7, size = 2048, chunk = 64, height = 60, load_radius = 256, focus = "player",
//           trees = 12, rocks = 6, color = { r, g, b } }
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

}  // namespace

void install_terrain(lua_State* L) {
    lua_register(L, "terrain", l_terrain);
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_ground_height), lua_setfield(L, -2, "ground_height");
    lua_pop(L, 1);
}
