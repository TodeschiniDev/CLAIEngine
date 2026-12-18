// Match vocabulary: strings{} (per language), change_environment{} (sky over time), game.finish(key).
#include "invasion.h"
#include "lua_support.h"

namespace {

// strings { pt = { amanheceu = "Amanheceu" }, en = { amanheceu = "Dawn" } }: pode aparecer varias vezes.
int l_strings(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "strings{} so pode aparecer ao carregar");
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_pushnil(L);
    while (lua_next(L, 1)) {
        if (lua_type(L, -2) != LUA_TSTRING || !lua_istable(L, -1))
            luaL_error(L, "strings{} e por idioma. Exemplo: strings { pt = { sair = \"Sair\" } }");
        auto& language = m.strings.by_language[lua_tostring(L, -2)];
        const int t = lua_gettop(L);
        lua_pushnil(L);
        while (lua_next(L, t)) {
            if (lua_type(L, -2) != LUA_TSTRING || lua_type(L, -1) != LUA_TSTRING)
                luaL_error(L, "strings{}: cada item e chave = \"texto\"");
            language[lua_tostring(L, -2)] = lua_tostring(L, -1);
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
    }
    return 0;
}

// change_environment { de = 540, ate = 600, ceu = {...}, nevoa = {...}, luz_geral = 0.4, sol = 0.5 } (segundos)
int l_change_environment(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "change_environment{} so pode aparecer na fase");
    luaL_checktype(L, 1, LUA_TTABLE);
    EnvironmentChange& x = m.environment.change;
    const Environment& a = m.environment;
    x.exists = true;
    for (int i = 0; i < 3; i++) x.sky[i] = a.sky[i], x.fog[i] = a.fog[i];
    x.ambient_light = a.ambient_light, x.sun = a.sun;
    x.from = field_num(L, "from", 0), x.to = field_num(L, "to", 0);
    if (x.to <= x.from) luaL_error(L, "change_environment{}: 'ate' precisa ser depois de 'de' (em segundos)");
    read_color_field(L, "sky", x.sky);
    read_color_field(L, "fog", x.fog);
    x.ambient_light = field_num(L, "ambient", x.ambient_light);
    x.sun = field_num(L, "sun", x.sun);
    return 0;
}

// game.finish(chave [, detalhe]): encerra a partida (vale a primeira vez). A chave vira texto na tela de fim; detalhe:
// lines under it, each "key value" ("time 3:12"), the key also from strings{}.
int l_finish(lua_State* L) {
    World& m = world(L);
    const char* key = luaL_checkstring(L, 1);
    if (!m.state.finish.empty()) return 0;
    m.state.finish = key;
    m.state.finish_detail = luaL_optstring(L, 2, "");
    m.events.add(m.state.step, std::string("fim da partida: ") + key);
    return 0;
}

// game.finished() -> chave do fim, ou nil.
int l_finished(lua_State* L) {
    const std::string& f = world(L).state.finish;
    if (f.empty()) lua_pushnil(L);
    else lua_pushstring(L, f.c_str());
    return 1;
}

// start_menu { titulo = "titulo", opcoes = { { "um_faroleiro", "jogadores 1" }, ... } }
int l_start_menu(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "start_menu{} so pode aparecer na fase");
    luaL_checktype(L, 1, LUA_TTABLE);
    StartMenu& x = m.start_menu;
    x = StartMenu{};
    x.exists = true;
    lua_getfield(L, 1, "title");
    x.title = lua_isstring(L, -1) ? lua_tostring(L, -1) : "";
    lua_pop(L, 1);
    if (lua_getfield(L, 1, "options") != LUA_TTABLE) luaL_error(L, "start_menu{} precisa de opcoes = { { \"texto\", \"comando\" } }");
    for (int i = 1;; i++) {
        if (lua_rawgeti(L, -1, i) == LUA_TNIL) {
            lua_pop(L, 1);
            break;
        }
        lua_rawgeti(L, -1, 1), lua_rawgeti(L, -2, 2);
        if (!lua_isstring(L, -2) || !lua_isstring(L, -1)) luaL_error(L, "start_menu{}: cada opcao e { \"texto\", \"comando\" }");
        x.options.push_back({lua_tostring(L, -2), lua_tostring(L, -1)});
        lua_pop(L, 3);
    }
    lua_pop(L, 1);
    if (x.options.empty()) luaL_error(L, "start_menu{} sem opcoes");
    return 0;
}

// game.invading() -> the entry an invasion started from (invasion.h), or nil in a plain match.
int l_invading(lua_State* L) {
    const int n = world(L).state.invading;
    if (n) lua_pushinteger(L, n);
    else lua_pushnil(L);
    return 1;
}

// game.border_left(x, z) -> meters to the base's border while inside it (0 = out), or nil: the base has no border.
int l_border_left(lua_State* L) {
    const double left = border_left(world(L).base, luaL_checknumber(L, 1), luaL_checknumber(L, 2));
    if (left < 0) lua_pushnil(L);
    else lua_pushnumber(L, left);
    return 1;
}

}  // namespace

void install_match(lua_State* L) {
    lua_register(L, "strings", l_strings);
    lua_register(L, "change_environment", l_change_environment);
    lua_register(L, "start_menu", l_start_menu);
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_finish), lua_setfield(L, -2, "finish");
    lua_pushcfunction(L, l_finished), lua_setfield(L, -2, "finished");
    lua_pushcfunction(L, l_invading), lua_setfield(L, -2, "invading");
    lua_pushcfunction(L, l_border_left), lua_setfield(L, -2, "border_left");
    lua_pop(L, 1);
}
