// math do Lua com a matematica propria (igual em qualquer sistema) e sem sorteio proprio.
#include "lauxlib.h"
#include "lua.h"
#include "matematica.h"

namespace {

// --- math com a matematica propria ---
template <double (*F)(double)>
int l_mat1(lua_State* L) {
    lua_pushnumber(L, F(luaL_checknumber(L, 1)));
    return 1;
}
int l_atan(lua_State* L) {
    lua_pushnumber(L, mat::atan2(luaL_checknumber(L, 1), luaL_optnumber(L, 2, 1)));
    return 1;
}
int l_log(lua_State* L) {
    double x = mat::log(luaL_checknumber(L, 1));
    if (!lua_isnoneornil(L, 2)) x /= mat::log(luaL_checknumber(L, 2));
    lua_pushnumber(L, x);
    return 1;
}

void campo(lua_State* L, const char* nome, lua_CFunction f) {
    lua_getglobal(L, "math");
    if (f) lua_pushcfunction(L, f);
    else lua_pushnil(L);
    lua_setfield(L, -2, nome);
    lua_pop(L, 1);
}

}  // namespace

void instalar_matematica(lua_State* L) {
    campo(L, "random", nullptr);
    campo(L, "randomseed", nullptr);
    campo(L, "sin", l_mat1<mat::sen>);
    campo(L, "cos", l_mat1<mat::cos>);
    campo(L, "tan", l_mat1<mat::tan>);
    campo(L, "asin", l_mat1<mat::asen>);
    campo(L, "acos", l_mat1<mat::acos>);
    campo(L, "exp", l_mat1<mat::exp>);
    campo(L, "atan", l_atan);
    campo(L, "log", l_log);
}
