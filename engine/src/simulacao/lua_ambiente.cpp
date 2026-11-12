// Vocabulario de apresentacao na fase: ambiente{}, luz{}, farol{}, painel{}. Nao muda a partida.
#include "lua_apoio.h"
#include <cstring>

namespace {

void exigir_carregando(lua_State* L, const char* o_que) {
    if (!mundo(L).carregando) luaL_error(L, "%s{} so pode aparecer na fase (ao carregar)", o_que);
    luaL_checktype(L, 1, LUA_TTABLE);
}

// ambiente { ceu = {r,g,b}, nevoa = {r,g,b}, nevoa_inicio = 8, nevoa_fim = 30, luz_geral = 0.1, sol = 0 }
int l_ambiente(lua_State* L) {
    exigir_carregando(L, "ambiente");
    Ambiente& a = mundo(L).ambiente;
    ler_cor_campo(L, "ceu", a.ceu);
    std::memcpy(a.nevoa, a.ceu, sizeof a.nevoa);
    ler_cor_campo(L, "nevoa", a.nevoa);
    a.nevoa_inicio = campo_num(L, "nevoa_inicio", a.nevoa_inicio);
    a.nevoa_fim = campo_num(L, "nevoa_fim", a.nevoa_fim);
    a.luz_geral = campo_num(L, "luz_geral", a.luz_geral);
    a.sol = campo_num(L, "sol", a.sol);
    return 0;
}

// luz { objeto = "faroleiro_1" ou x, y, z, cor = {...}, alcance = 5, intensidade = 1, combustivel = "oleo", reserva = 20 }
int l_luz(lua_State* L) {
    exigir_carregando(L, "luz");
    Mundo& m = mundo(L);
    if (m.luzes.size() >= 8) luaL_error(L, "no maximo 8 luzes por fase");
    Luz l;
    l.objeto = campo_texto(L, "objeto");
    l.pos = {campo_num(L, "x", 0), campo_num(L, "y", 0), campo_num(L, "z", 0)};
    ler_cor(L, l.cor);
    l.alcance = campo_num(L, "alcance", l.alcance);
    l.intensidade = campo_num(L, "intensidade", l.intensidade);
    l.borda = campo_num(L, "borda", l.borda);
    if (l.borda < 0 || l.borda > 1) luaL_error(L, "luz{}: borda de 0 a 1");
    l.combustivel = campo_texto(L, "combustivel");
    l.reserva = campo_num(L, "reserva", l.reserva);
    m.luzes.push_back(l);
    return 0;
}

// farol { objeto = "farol_lampada" ou x, y, z, cor, alcance, intensidade, abertura, giro, inclinacao, combustivel, reserva }
int l_farol(lua_State* L) {
    exigir_carregando(L, "farol");
    Farol& f = mundo(L).farol;
    if (f.existe) luaL_error(L, "so um farol por fase");
    f.existe = true;
    f.objeto = campo_texto(L, "objeto");
    f.pos = {campo_num(L, "x", 0), campo_num(L, "y", 0), campo_num(L, "z", 0)};
    ler_cor(L, f.cor);
    f.alcance = campo_num(L, "alcance", f.alcance);
    f.intensidade = campo_num(L, "intensidade", f.intensidade);
    f.abertura = campo_num(L, "abertura", f.abertura);
    f.giro = campo_num(L, "giro", f.giro);
    f.inclinacao = campo_num(L, "inclinacao", f.inclinacao);
    f.combustivel = campo_texto(L, "combustivel");
    f.reserva = campo_num(L, "reserva", f.reserva);
    return 0;
}

// enfeite { objeto = "faroleiro_1", forma = "esfera" | "caixa", tamanho = 0.1, x, y, z (desvio), cor, brilho = 1 }
int l_enfeite(lua_State* L) {
    exigir_carregando(L, "enfeite");
    Enfeite e;
    e.objeto = campo_texto(L, "objeto");
    if (e.objeto.empty()) luaL_error(L, "enfeite{} precisa de objeto. Exemplo: enfeite { objeto = \"heroi\", y = 0.5 }");
    std::string forma = campo_texto(L, "forma", "caixa");
    if (forma != "caixa" && forma != "esfera") luaL_error(L, "enfeite{}: forma e \"caixa\" ou \"esfera\"");
    e.forma = forma == "esfera" ? Forma::esfera : Forma::caixa;
    e.tamanho = campo_num(L, "tamanho", e.tamanho);
    e.desvio = {campo_num(L, "x", 0), campo_num(L, "y", 0), campo_num(L, "z", 0)};
    ler_cor(L, e.cor);
    e.brilho = campo_num(L, "brilho", 0);
    mundo(L).enfeites.push_back(e);
    return 0;
}

// painel { objeto = "farol_lampada", valor = "oleo", rotulo = "Oleo", maximo = 100, x, y, largura, cor }
int l_painel(lua_State* L) {
    exigir_carregando(L, "painel");
    Painel p;
    p.objeto = campo_texto(L, "objeto");
    p.valor = campo_texto(L, "valor");
    if (p.objeto.empty() || p.valor.empty())
        luaL_error(L, "painel{} precisa de objeto e valor. Exemplo: painel { objeto = \"farol\", valor = \"oleo\" }");
    p.rotulo = campo_texto(L, "rotulo");
    p.maximo = campo_num(L, "maximo", p.maximo);
    p.x = campo_num(L, "x", p.x);
    p.y = campo_num(L, "y", p.y);
    p.largura = campo_num(L, "largura", p.largura);
    ler_cor(L, p.cor);
    if (p.maximo <= 0) luaL_error(L, "painel{}: maximo precisa ser maior que zero");
    mundo(L).paineis.push_back(p);
    return 0;
}

}  // namespace

void instalar_ambiente(lua_State* L) {
    lua_register(L, "ambiente", l_ambiente);
    lua_register(L, "luz", l_luz);
    lua_register(L, "farol", l_farol);
    lua_register(L, "painel", l_painel);
    lua_register(L, "enfeite", l_enfeite);
}
