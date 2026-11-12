// Vocabulario da partida: textos{} (por idioma), mudar_ambiente{} (ceu que muda com o tempo), jogo.fim(chave).
#include "lua_apoio.h"

namespace {

// textos { pt = { amanheceu = "Amanheceu" }, en = { amanheceu = "Dawn" } }: pode aparecer varias vezes.
int l_textos(lua_State* L) {
    Mundo& m = mundo(L);
    if (!m.carregando) luaL_error(L, "textos{} so pode aparecer ao carregar");
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_pushnil(L);
    while (lua_next(L, 1)) {
        if (lua_type(L, -2) != LUA_TSTRING || !lua_istable(L, -1))
            luaL_error(L, "textos{} e por idioma. Exemplo: textos { pt = { sair = \"Sair\" } }");
        auto& idioma = m.textos.por_idioma[lua_tostring(L, -2)];
        const int t = lua_gettop(L);
        lua_pushnil(L);
        while (lua_next(L, t)) {
            if (lua_type(L, -2) != LUA_TSTRING || lua_type(L, -1) != LUA_TSTRING)
                luaL_error(L, "textos{}: cada item e chave = \"texto\"");
            idioma[lua_tostring(L, -2)] = lua_tostring(L, -1);
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
    }
    return 0;
}

void ler_trio(lua_State* L, const char* campo, float cor[3]) {
    if (lua_getfield(L, 1, campo) == LUA_TTABLE)
        for (int i = 0; i < 3; i++) lua_rawgeti(L, -1, i + 1), cor[i] = float(luaL_checknumber(L, -1)), lua_pop(L, 1);
    lua_pop(L, 1);
}

// mudar_ambiente { de = 540, ate = 600, ceu = {...}, nevoa = {...}, luz_geral = 0.4, sol = 0.5 } (segundos)
int l_mudar_ambiente(lua_State* L) {
    Mundo& m = mundo(L);
    if (!m.carregando) luaL_error(L, "mudar_ambiente{} so pode aparecer na fase");
    luaL_checktype(L, 1, LUA_TTABLE);
    MudancaAmbiente& x = m.ambiente.mudanca;
    const Ambiente& a = m.ambiente;
    x.existe = true;
    for (int i = 0; i < 3; i++) x.ceu[i] = a.ceu[i], x.nevoa[i] = a.nevoa[i];
    x.luz_geral = a.luz_geral, x.sol = a.sol;
    x.de = campo_num(L, "de", 0), x.ate = campo_num(L, "ate", 0);
    if (x.ate <= x.de) luaL_error(L, "mudar_ambiente{}: 'ate' precisa ser depois de 'de' (em segundos)");
    ler_trio(L, "ceu", x.ceu);
    ler_trio(L, "nevoa", x.nevoa);
    x.luz_geral = campo_num(L, "luz_geral", x.luz_geral);
    x.sol = campo_num(L, "sol", x.sol);
    return 0;
}

// jogo.fim(chave): encerra a partida (vale a primeira vez). A chave vira texto na tela de fim.
int l_fim(lua_State* L) {
    Mundo& m = mundo(L);
    const char* chave = luaL_checkstring(L, 1);
    if (!m.estado.fim.empty()) return 0;
    m.estado.fim = chave;
    m.registro.anotar(m.estado.passo, std::string("fim da partida: ") + chave);
    return 0;
}

// jogo.acabou() -> chave do fim, ou nil.
int l_acabou(lua_State* L) {
    const std::string& f = mundo(L).estado.fim;
    if (f.empty()) lua_pushnil(L);
    else lua_pushstring(L, f.c_str());
    return 1;
}

// menu_inicial { titulo = "titulo", opcoes = { { "um_faroleiro", "jogadores 1" }, ... } }
int l_menu_inicial(lua_State* L) {
    Mundo& m = mundo(L);
    if (!m.carregando) luaL_error(L, "menu_inicial{} so pode aparecer na fase");
    luaL_checktype(L, 1, LUA_TTABLE);
    MenuInicial& x = m.menu_inicial;
    x = MenuInicial{};
    x.existe = true;
    lua_getfield(L, 1, "titulo");
    x.titulo = lua_isstring(L, -1) ? lua_tostring(L, -1) : "";
    lua_pop(L, 1);
    if (lua_getfield(L, 1, "opcoes") != LUA_TTABLE) luaL_error(L, "menu_inicial{} precisa de opcoes = { { \"texto\", \"comando\" } }");
    for (int i = 1;; i++) {
        if (lua_rawgeti(L, -1, i) == LUA_TNIL) {
            lua_pop(L, 1);
            break;
        }
        lua_rawgeti(L, -1, 1), lua_rawgeti(L, -2, 2);
        if (!lua_isstring(L, -2) || !lua_isstring(L, -1)) luaL_error(L, "menu_inicial{}: cada opcao e { \"texto\", \"comando\" }");
        x.opcoes.push_back({lua_tostring(L, -2), lua_tostring(L, -1)});
        lua_pop(L, 3);
    }
    lua_pop(L, 1);
    if (x.opcoes.empty()) luaL_error(L, "menu_inicial{} sem opcoes");
    return 0;
}

}  // namespace

void instalar_partida(lua_State* L) {
    lua_register(L, "textos", l_textos);
    lua_register(L, "mudar_ambiente", l_mudar_ambiente);
    lua_register(L, "menu_inicial", l_menu_inicial);
    lua_getglobal(L, "jogo");
    lua_pushcfunction(L, l_fim), lua_setfield(L, -2, "fim");
    lua_pushcfunction(L, l_acabou), lua_setfield(L, -2, "acabou");
    lua_pop(L, 1);
}
