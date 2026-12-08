// math do Lua com a matematica propria (igual em qualquer sistema) e sem sorteio proprio.
#include "lauxlib.h"
#include "lua.h"
#include "detmath.h"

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

void field(lua_State* L, const char* name, lua_CFunction f) {
    lua_getglobal(L, "math");
    if (f) lua_pushcfunction(L, f);
    else lua_pushnil(L);
    lua_setfield(L, -2, name);
    lua_pop(L, 1);
}

}  // namespace

void install_math(lua_State* L) {
    field(L, "random", nullptr);
    field(L, "randomseed", nullptr);
    field(L, "sin", l_mat1<mat::sin>);
    field(L, "cos", l_mat1<mat::cos>);
    field(L, "tan", l_mat1<mat::tan>);
    field(L, "asin", l_mat1<mat::asin>);
    field(L, "acos", l_mat1<mat::acos>);
    field(L, "exp", l_mat1<mat::exp>);
    field(L, "atan", l_atan);
    field(L, "log", l_log);
}
