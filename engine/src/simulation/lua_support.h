// Shared helpers for files that talk to Lua (script.cpp and lua_*.cpp).
#pragma once
#include "world.h"
#include "lauxlib.h"
#include "lua.h"
#include <string>

inline World& world(lua_State* L) { return **static_cast<World**>(lua_getextraspace(L)); }

inline Object& object_arg(lua_State* L, int i) {
    World& m = world(L);
    lua_Integer n = luaL_checkinteger(L, i);
    if (n < 1 || n > (lua_Integer)m.state.objects.size())
        luaL_error(L, "objeto %d nao existe (ha %d objetos)", (int)n, (int)m.state.objects.size());
    return m.state.objects[size_t(n - 1)];
}

inline double field_num(lua_State* L, const char* name, double fallback) {
    lua_getfield(L, 1, name);
    double v = lua_isnil(L, -1) ? fallback : luaL_checknumber(L, -1);
    lua_pop(L, 1);
    return v;
}

inline int push_vector(lua_State* L, Vector3 v) {
    lua_pushnumber(L, v.x);
    lua_pushnumber(L, v.y);
    lua_pushnumber(L, v.z);
    return 3;
}

// Optional list of 3 numbers (0-1) in a field of the table at index 1. E.g. sky = { 0.1, 0.1, 0.2 }
inline void read_color_field(lua_State* L, const char* field, float color[3]) {
    if (lua_getfield(L, 1, field) == LUA_TTABLE) {
        for (int i = 0; i < 3; i++) {
            lua_rawgeti(L, -1, i + 1);
            if (!lua_isnumber(L, -1))
                luaL_error(L, "%s e uma lista de 3 numeros de 0 a 1. Exemplo: %s = { 1, 0.5, 0 }", field, field);
            color[i] = float(lua_tonumber(L, -1));
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);
}

// cor = { r, g, b } (0 a 1), opcional
inline void read_color(lua_State* L, float color[3]) { read_color_field(L, "color", color); }

// Text in a field of the table at index 1; missing field = the default.
// A field that is a number or the name of a game number (tunable{}): read now, or by name every frame.
inline void number_or_tunable(lua_State* L, const char* field, double& value, std::string& name) {
    if (lua_getfield(L, 1, field) == LUA_TSTRING) name = lua_tostring(L, -1);
    else if (!lua_isnil(L, -1)) value = luaL_checknumber(L, -1);
    lua_pop(L, 1);
}

inline std::string field_text(lua_State* L, const char* name, const std::string& fallback = "") {
    lua_getfield(L, 1, name);
    std::string r = lua_isstring(L, -1) ? lua_tostring(L, -1) : fallback;
    lua_pop(L, 1);
    return r;
}

// Level-only vocabulary: error outside loading; argument 1 must be a table.
inline void require_loading(lua_State* L, const char* desc) {
    if (!world(L).loading) luaL_error(L, "%s{} so pode aparecer na fase (ao carregar)", desc);
    luaL_checktype(L, 1, LUA_TTABLE);
}
