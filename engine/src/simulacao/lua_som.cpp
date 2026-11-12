// Vocabulario de som: som{} na fase (receita); jogo.som(nome) nos comportamentos. Nao muda a partida.
#include "lua_apoio.h"
#include <string>

namespace {

std::string texto(lua_State* L, const char* campo, const std::string& padrao) {
    lua_getfield(L, 1, campo);
    std::string r = lua_isstring(L, -1) ? lua_tostring(L, -1) : padrao;
    lua_pop(L, 1);
    return r;
}

// som { nome = "mar", tipo = "ruido", frequencia, duracao, volume, ataque, suave, repetir }
int l_som_receita(lua_State* L) {
    Mundo& m = mundo(L);
    if (!m.carregando) luaL_error(L, "som{} so pode aparecer na fase (ao carregar); na partida, use jogo.som(nome)");
    luaL_checktype(L, 1, LUA_TTABLE);
    ReceitaSom r;
    r.nome = texto(L, "nome", "");
    if (r.nome.empty()) luaL_error(L, "som{} sem nome. Exemplo: som { nome = \"sino\", frequencia = 440 }");
    r.tipo = texto(L, "tipo", r.tipo);
    if (r.tipo != "tom" && r.tipo != "ruido") luaL_error(L, "som '%s': tipo e \"tom\" ou \"ruido\"", r.nome.c_str());
    r.frequencia = campo_num(L, "frequencia", r.frequencia);
    r.duracao = campo_num(L, "duracao", r.duracao);
    r.volume = campo_num(L, "volume", r.volume);
    r.ataque = campo_num(L, "ataque", r.ataque);
    r.suave = campo_num(L, "suave", r.suave);
    lua_getfield(L, 1, "repetir");
    r.repetir = lua_toboolean(L, -1);
    lua_pop(L, 1);
    if (r.duracao <= 0 || r.duracao > 30) luaL_error(L, "som '%s': duracao de 0 a 30 segundos", r.nome.c_str());
    if (r.volume < 0 || r.volume > 1) luaL_error(L, "som '%s': volume de 0 a 1", r.nome.c_str());
    if (r.suave < 0 || r.suave >= 1) luaL_error(L, "som '%s': suave de 0 a 0.999", r.nome.c_str());
    for (const ReceitaSom& o : m.receitas_som)
        if (o.nome == r.nome) luaL_error(L, "ja existe um som chamado '%s'", r.nome.c_str());
    m.receitas_som.push_back(r);
    return 0;
}

// jogo.som(nome): toca o som (na janela; nos testes, so anota).
int l_som(lua_State* L) {
    Mundo& m = mundo(L);
    std::string nome = luaL_checkstring(L, 1);
    bool existe = false;
    for (const ReceitaSom& r : m.receitas_som) existe = existe || r.nome == nome;
    if (!existe) luaL_error(L, "jogo.som: nao ha som chamado '%s' (defina com som{} na fase)", nome.c_str());
    m.sons_pendentes.push_back(nome);
    m.sons_tocados.push_back({m.estado.passo, nome});
    if (m.sons_tocados.size() > 50) m.sons_tocados.erase(m.sons_tocados.begin());
    return 0;
}

}  // namespace

void instalar_som(lua_State* L) {
    lua_register(L, "som", l_som_receita);
    lua_getglobal(L, "jogo");
    lua_pushcfunction(L, l_som), lua_setfield(L, -2, "som");
    lua_pop(L, 1);
}
