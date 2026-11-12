// Apoio comum aos arquivos que falam com o Lua (script.cpp e os lua_*.cpp).
#pragma once
#include "mundo.h"
#include "lauxlib.h"
#include "lua.h"
#include <string>

inline Mundo& mundo(lua_State* L) { return **static_cast<Mundo**>(lua_getextraspace(L)); }

inline Objeto& objeto_arg(lua_State* L, int i) {
    Mundo& m = mundo(L);
    lua_Integer n = luaL_checkinteger(L, i);
    if (n < 1 || n > (lua_Integer)m.estado.objetos.size())
        luaL_error(L, "objeto %d nao existe (ha %d objetos)", (int)n, (int)m.estado.objetos.size());
    return m.estado.objetos[size_t(n - 1)];
}

inline double campo_num(lua_State* L, const char* nome, double padrao) {
    lua_getfield(L, 1, nome);
    double v = lua_isnil(L, -1) ? padrao : luaL_checknumber(L, -1);
    lua_pop(L, 1);
    return v;
}

inline int empilhar(lua_State* L, Vetor v) {
    lua_pushnumber(L, v.x);
    lua_pushnumber(L, v.y);
    lua_pushnumber(L, v.z);
    return 3;
}

// Lista de 3 numeros (0 a 1) num campo da tabela do indice 1, opcional. Ex.: ceu = { 0.1, 0.1, 0.2 }
inline void ler_cor_campo(lua_State* L, const char* campo, float cor[3]) {
    if (lua_getfield(L, 1, campo) == LUA_TTABLE) {
        for (int i = 0; i < 3; i++) {
            lua_rawgeti(L, -1, i + 1);
            if (!lua_isnumber(L, -1))
                luaL_error(L, "%s e uma lista de 3 numeros de 0 a 1. Exemplo: %s = { 1, 0.5, 0 }", campo, campo);
            cor[i] = float(lua_tonumber(L, -1));
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);
}

// cor = { r, g, b } (0 a 1), opcional
inline void ler_cor(lua_State* L, float cor[3]) { ler_cor_campo(L, "cor", cor); }

// Texto num campo da tabela do indice 1; sem o campo, o padrao.
inline std::string campo_texto(lua_State* L, const char* nome, const std::string& padrao = "") {
    lua_getfield(L, 1, nome);
    std::string r = lua_isstring(L, -1) ? lua_tostring(L, -1) : padrao;
    lua_pop(L, 1);
    return r;
}
