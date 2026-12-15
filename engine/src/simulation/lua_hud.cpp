// HUD vocabulary in the level (presentation.h): panel{}, icon{}, crosshair{}, hurt{}.
#include "lua_support.h"

namespace {

// panel { object = "lamp", value = "oil", label = "Oil", max = 100, x, y, width, color }
int l_panel(lua_State* L) {
    require_loading(L, "panel");
    Panel p;
    p.object = field_text(L, "object");
    p.value = field_text(L, "value");
    if (p.object.empty() || p.value.empty())
        luaL_error(L, "panel{} precisa de objeto e valor. Exemplo: panel { object = \"farol\", value = \"oleo\" }");
    p.label = field_text(L, "label");
    p.max_value = field_num(L, "max", p.max_value);
    p.x = field_num(L, "x", p.x);
    p.y = field_num(L, "y", p.y);
    p.width = field_num(L, "width", p.width);
    read_color(L, p.color);
    lua_getfield(L, 1, "text");
    p.text = lua_toboolean(L, -1);
    lua_pop(L, 1);
    if (p.max_value <= 0) luaL_error(L, "panel{}: maximo precisa ser maior que zero");
    world(L).panels.push_back(p);
    return 0;
}

// crosshair { object = "player", value = "aiming", spread = "spread", hit = "hit" }
int l_crosshair(lua_State* L) {
    require_loading(L, "crosshair");
    world(L).crosshair = {field_text(L, "object"), field_text(L, "value"), field_text(L, "spread"), field_text(L, "hit")};
    return 0;
}

// hurt { object = "player", value = "hurt", x = "hurt_x", z = "hurt_z" }
int l_hurt(lua_State* L) {
    require_loading(L, "hurt");
    world(L).hurt = {field_text(L, "object"), field_text(L, "value"), field_text(L, "x"), field_text(L, "z")};
    return 0;
}

int l_icon(lua_State* L) {
    require_loading(L, "icon");
    World& m = world(L);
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

void install_hud(lua_State* L) {
    lua_register(L, "panel", l_panel);
    lua_register(L, "icon", l_icon);
    lua_register(L, "crosshair", l_crosshair);
    lua_register(L, "hurt", l_hurt);
}
