// icon{} in the level: a picture on the screen chosen by a value (presentation.h).
#include "lua_support.h"

namespace {

int l_icon(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "icon{} so pode aparecer ao carregar a fase");
    luaL_checktype(L, 1, LUA_TTABLE);
    Icon c;
    c.object = field_text(L, "object"), c.value = field_text(L, "value");
    c.x = field_num(L, "x", c.x), c.y = field_num(L, "y", c.y), c.size = field_num(L, "size", c.size);
    if (lua_getfield(L, 1, "images") == LUA_TTABLE)
        for (lua_Integer i = 1; lua_rawgeti(L, -1, i) == LUA_TSTRING; i++) c.images.push_back(lua_tostring(L, -1)), lua_pop(L, 1);
    lua_pop(L, 2);
    if (lua_getfield(L, 1, "colors") == LUA_TTABLE)
        for (lua_Integer i = 1; lua_rawgeti(L, -1, i) == LUA_TTABLE; i++) {
            std::array<float, 3> rgb = {1, 1, 1};
            for (int k = 0; k < 3; k++) {
                lua_rawgeti(L, -1, k + 1);
                rgb[size_t(k)] = float(luaL_optnumber(L, -1, 1));
                lua_pop(L, 1);
            }
            c.colors.push_back(rgb);
            lua_pop(L, 1);
        }
    lua_pop(L, 2);
    if (c.object.empty() || c.value.empty() || c.images.empty())
        luaL_error(L, "icon{} precisa de object, value e images. Exemplo: icon { object = \"player\", value = \"seen\", images = { \"hud/eye.png\" } }");
    m.icons.push_back(c);
    return 0;
}

}  // namespace

void install_hud(lua_State* L) { lua_register(L, "icon", l_icon); }
