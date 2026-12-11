// Valores guardados nos objetos: game.value(eu, "oleo"), game.set(eu, "oleo", 80), e valores = {...} na criacao.
// Ajustes do jogo: tuning{...} (arquivo tuning.lua) e game.tuning("NOME").
// E onde mora o que o comportamento precisa lembrar (o Lua nao guarda estado proprio).
#include "lua_support.h"

namespace {

Value read_value(lua_State* L, int i, const char* key) {
    Value v;
    if (lua_type(L, i) == LUA_TNUMBER) v.number = lua_tonumber(L, i);
    else if (lua_type(L, i) == LUA_TSTRING) v.text = true, v.str = lua_tostring(L, i);
    else luaL_error(L, "valor '%s' precisa ser numero ou texto (veio %s)", key, luaL_typename(L, i));
    return v;
}

// game.value(eu, nome [, padrao]) -> numero, texto, ou o padrao (nil se nao houver).
int l_value(lua_State* L) {
    Object& o = object_arg(L, 1);
    auto it = o.values.find(luaL_checkstring(L, 2));
    if (it == o.values.end()) {
        lua_settop(L, 3);
        return 1;
    }
    if (it->second.text) lua_pushstring(L, it->second.str.c_str());
    else lua_pushnumber(L, it->second.number);
    return 1;
}

// game.set(eu, nome, valor): valor nil apaga.
int l_set(lua_State* L) {
    Object& o = object_arg(L, 1);
    const char* key = luaL_checkstring(L, 2);
    if (lua_isnoneornil(L, 3)) o.values.erase(key);
    else o.values[key] = read_value(L, 3, key);
    return 0;
}

// tuning { VELOCIDADE = 2.5, ... }: so ao carregar (arquivo tuning.lua do jogo).
int l_tuning_table(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "tuning{} so pode aparecer ao carregar (tuning.lua)");
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_pushnil(L);
    while (lua_next(L, 1)) {
        if (lua_type(L, -2) != LUA_TSTRING) luaL_error(L, "tuning{ NOME = valor }: os nomes precisam ser texto");
        const char* key = lua_tostring(L, -2);
        m.tuning[key] = read_value(L, -1, key);
        lua_pop(L, 1);
    }
    return 0;
}

// tunable { group = "Jogador", name = "RUN_SPEED", value = 6, min = 2, max = 12, text = "correndo (m/s)", behavior = "player" }:
// a number in the editor's Ajustes do jogo panel, in that group, in the order they come; with behavior, also in the
// window a click on such a character opens. The owner's tuning.lua wins.
int l_tunable(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "tunable{} so pode aparecer ao carregar");
    luaL_checktype(L, 1, LUA_TTABLE);
    Tunable t;
    t.group = field_text(L, "group", "Geral"), t.name = field_text(L, "name"), t.text = field_text(L, "text");
    t.behavior = field_text(L, "behavior"), t.pose = field_text(L, "pose");
    t.value = field_num(L, "value", 0), t.min = field_num(L, "min", 0), t.max = field_num(L, "max", 1);
    if (t.name.empty() || t.min >= t.max || t.value < t.min || t.value > t.max)
        luaL_error(L, "tunable{} precisa de name e min <= value <= max. Exemplo: tunable { group = \"Jogador\", name = \"RUN_SPEED\", value = 6, min = 2, max = 12, text = \"correndo (m/s)\" }");
    for (const Tunable& o : m.tunables)
        if (o.name == t.name) luaL_error(L, "tunable{}: '%s' aparece duas vezes", t.name.c_str());
    m.tunables.push_back(t);
    if (!m.tuning.count(t.name)) m.tuning[t.name] = Value{false, t.value, ""};
    return 0;
}

// game.tuning("NOME") -> o valor do tuning.lua. Nome que nao existe e erro (pega erro de digitacao).
int l_tuning(lua_State* L) {
    World& m = world(L);
    const char* name = luaL_checkstring(L, 1);
    auto it = m.tuning.find(name);
    if (it == m.tuning.end()) luaL_error(L, "ajuste '%s' nao existe (confira o tuning.lua)", name);
    if (it->second.text) lua_pushstring(L, it->second.str.c_str());
    else lua_pushnumber(L, it->second.number);
    return 1;
}

}  // namespace

// Le o campo valores = { oleo = 100, dono = "x" } da tabela no indice 1 (criacao de objeto).
void read_values(lua_State* L, Object& o) {
    if (lua_getfield(L, 1, "values") == LUA_TTABLE) {
        const int t = lua_gettop(L);
        lua_pushnil(L);
        while (lua_next(L, t)) {
            if (lua_type(L, -2) != LUA_TSTRING) luaL_error(L, "valores = { name = valor }: os nomes precisam ser texto");
            const char* key = lua_tostring(L, -2);
            o.values[key] = read_value(L, -1, key);
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);
}

void install_values(lua_State* L) {
    lua_register(L, "tuning", l_tuning_table);
    lua_register(L, "tunable", l_tunable);
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_value), lua_setfield(L, -2, "value");
    lua_pushcfunction(L, l_set), lua_setfield(L, -2, "set");
    lua_pushcfunction(L, l_tuning), lua_setfield(L, -2, "tuning");
    lua_pop(L, 1);
}
