// Valores guardados nos objetos: jogo.valor(eu, "oleo"), jogo.definir(eu, "oleo", 80), e valores = {...} na criacao.
// Ajustes do jogo: ajustes{...} (arquivo ajustes.lua) e jogo.ajuste("NOME").
// E onde mora o que o comportamento precisa lembrar (o Lua nao guarda estado proprio).
#include "lua_apoio.h"

namespace {

Valor ler_valor(lua_State* L, int i, const char* chave) {
    Valor v;
    if (lua_type(L, i) == LUA_TNUMBER) v.numero = lua_tonumber(L, i);
    else if (lua_type(L, i) == LUA_TSTRING) v.texto = true, v.str = lua_tostring(L, i);
    else luaL_error(L, "valor '%s' precisa ser numero ou texto (veio %s)", chave, luaL_typename(L, i));
    return v;
}

// jogo.valor(eu, nome [, padrao]) -> numero, texto, ou o padrao (nil se nao houver).
int l_valor(lua_State* L) {
    Objeto& o = objeto_arg(L, 1);
    auto it = o.valores.find(luaL_checkstring(L, 2));
    if (it == o.valores.end()) {
        lua_settop(L, 3);
        return 1;
    }
    if (it->second.texto) lua_pushstring(L, it->second.str.c_str());
    else lua_pushnumber(L, it->second.numero);
    return 1;
}

// jogo.definir(eu, nome, valor): valor nil apaga.
int l_definir(lua_State* L) {
    Objeto& o = objeto_arg(L, 1);
    const char* chave = luaL_checkstring(L, 2);
    if (lua_isnoneornil(L, 3)) o.valores.erase(chave);
    else o.valores[chave] = ler_valor(L, 3, chave);
    return 0;
}

// ajustes { VELOCIDADE = 2.5, ... }: so ao carregar (arquivo ajustes.lua do jogo).
int l_ajustes(lua_State* L) {
    Mundo& m = mundo(L);
    if (!m.carregando) luaL_error(L, "ajustes{} so pode aparecer ao carregar (ajustes.lua)");
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_pushnil(L);
    while (lua_next(L, 1)) {
        if (lua_type(L, -2) != LUA_TSTRING) luaL_error(L, "ajustes{ NOME = valor }: os nomes precisam ser texto");
        const char* chave = lua_tostring(L, -2);
        m.ajustes[chave] = ler_valor(L, -1, chave);
        lua_pop(L, 1);
    }
    return 0;
}

// jogo.ajuste("NOME") -> o valor do ajustes.lua. Nome que nao existe e erro (pega erro de digitacao).
int l_ajuste(lua_State* L) {
    Mundo& m = mundo(L);
    const char* nome = luaL_checkstring(L, 1);
    auto it = m.ajustes.find(nome);
    if (it == m.ajustes.end()) luaL_error(L, "ajuste '%s' nao existe (confira o ajustes.lua)", nome);
    if (it->second.texto) lua_pushstring(L, it->second.str.c_str());
    else lua_pushnumber(L, it->second.numero);
    return 1;
}

}  // namespace

// Le o campo valores = { oleo = 100, dono = "x" } da tabela no indice 1 (criacao de objeto).
void ler_valores(lua_State* L, Objeto& o) {
    if (lua_getfield(L, 1, "valores") == LUA_TTABLE) {
        const int t = lua_gettop(L);
        lua_pushnil(L);
        while (lua_next(L, t)) {
            if (lua_type(L, -2) != LUA_TSTRING) luaL_error(L, "valores = { nome = valor }: os nomes precisam ser texto");
            const char* chave = lua_tostring(L, -2);
            o.valores[chave] = ler_valor(L, -1, chave);
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);
}

void instalar_valores(lua_State* L) {
    lua_register(L, "ajustes", l_ajustes);
    lua_getglobal(L, "jogo");
    lua_pushcfunction(L, l_valor), lua_setfield(L, -2, "valor");
    lua_pushcfunction(L, l_definir), lua_setfield(L, -2, "definir");
    lua_pushcfunction(L, l_ajuste), lua_setfield(L, -2, "ajuste");
    lua_pop(L, 1);
}
