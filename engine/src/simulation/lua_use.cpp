// use("combat"): runs game/combat.lua once and gives what it returns, so a game's rules are not one long file.
// A map may have its own file of the same name (maps/valley/map.lua): it comes first.
// The file returns a table of functions and constants; the game gets it locked (no state hidden in it).
#include "editing.h"
#include "lua_support.h"
#include <fstream>
#include <sstream>
#include <string>

namespace {

const char* const USED_KEY = "claie.used";

int l_locked(lua_State* L) { return luaL_error(L, "o que use() devolve nao muda: guarde dados nos valores do objeto (game.set)"); }

int l_use(lua_State* L) {
    const std::string name = luaL_checkstring(L, 1);
    lua_getfield(L, LUA_REGISTRYINDEX, USED_KEY);
    if (lua_getfield(L, -1, name.c_str()) != LUA_TNIL) return 1;
    lua_pop(L, 1);
    World& m = world(L);
    for (char c : name)
        if (!isalnum((unsigned char)c) && c != '_') luaL_error(L, "use(\"%s\"): so letras, numeros e _ (o arquivo fica na pasta do jogo)", name.c_str());
    bool good = false;
    {
        std::ifstream f(used_file(m, name), std::ios::binary);
        std::stringstream text;
        if (f) text << f.rdbuf(), m.used[name] = text.str(), good = true;
    }
    if (!good) luaL_error(L, "use(\"%s\"): nao achei %s.lua na pasta do jogo", name.c_str(), name.c_str());
    const std::string& source = m.used[name];
    if (luaL_loadbuffer(L, source.data(), source.size(), ("@" + name + ".lua").c_str()) != LUA_OK) return lua_error(L);
    lua_call(L, 0, 1);
    if (!lua_istable(L, -1)) luaL_error(L, "use(\"%s\"): o arquivo precisa terminar com return { ... }", name.c_str());
    for (lua_pushnil(L); lua_next(L, -2); lua_pop(L, 1))
        if (lua_istable(L, -1)) luaL_error(L, "use(\"%s\"): so funcoes, numeros e textos na tabela devolvida", name.c_str());
    lua_newtable(L), lua_newtable(L);  // an empty one in front of it: reads pass, writes do not
    lua_pushvalue(L, -3), lua_setfield(L, -2, "__index");
    lua_pushvalue(L, -3), lua_setfield(L, -2, "used");
    lua_pushcfunction(L, l_locked), lua_setfield(L, -2, "__newindex");
    lua_pushstring(L, "trancada"), lua_setfield(L, -2, "__metatable");
    lua_setmetatable(L, -2);
    lua_remove(L, -2);
    lua_pushvalue(L, -1);
    lua_setfield(L, -3, name.c_str());
    return 1;
}

}  // namespace

void install_use(lua_State* L) {
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, USED_KEY);
    lua_register(L, "use", l_use);
}
