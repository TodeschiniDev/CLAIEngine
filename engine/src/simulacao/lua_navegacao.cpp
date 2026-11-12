// Vocabulario de espaco: navegacao{} na fase; jogo.rumo(), jogo.perto() e jogo.no_feixe() nos comportamentos.
#include "lua_apoio.h"
#include "matematica.h"
#include <cmath>

namespace {

// navegacao { raio = 0.4, altura = 1, degrau = 0.5, tamanho = 30, celula = 0.2 }
int l_navegacao(lua_State* L) {
    Mundo& m = mundo(L);
    if (!m.carregando) luaL_error(L, "navegacao{} so pode aparecer na fase (ao carregar)");
    if (lua_isnoneornil(L, 1)) lua_newtable(L);
    luaL_checktype(L, 1, LUA_TTABLE);
    ConfigNavegacao& c = m.config_navegacao;
    c.ligada = true;
    c.raio = campo_num(L, "raio", c.raio);
    c.altura = campo_num(L, "altura", c.altura);
    c.degrau = campo_num(L, "degrau", c.degrau);
    c.tamanho = campo_num(L, "tamanho", c.tamanho);
    c.celula = campo_num(L, "celula", c.celula);
    if (c.raio <= 0 || c.altura <= 0 || c.tamanho <= 0 || c.celula <= 0 || c.degrau < 0)
        luaL_error(L, "navegacao{}: raio, altura, tamanho e celula precisam ser maiores que zero");
    return 0;
}

// jogo.rumo(eu, x, y, z) -> dx, dz, falta: direcao (no chao, tamanho 1) para seguir o caminho ate x, y, z
// e quantos metros faltam. Ja chegou: 0, 0, 0. Sem caminho (ou fase sem navegacao{}): nil.
int l_rumo(lua_State* L) {
    Mundo& m = mundo(L);
    Objeto& o = objeto_arg(L, 1);
    if (!m.navegacao.pronta()) luaL_error(L, "jogo.rumo precisa de navegacao{} na fase");
    Vetor alvo{luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    Vetor aqui = m.fisica.posicao(o.corpo);
    std::vector<Vetor> pts = m.navegacao.caminho(aqui, alvo);
    if (pts.empty()) return 0;
    // Distancia no chao, a partir de onde o objeto esta (o primeiro ponto e o chao embaixo dele)
    auto plano = [](Vetor a, Vetor b) { return std::sqrt((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z)); };
    constexpr double PERTO = 0.1;
    size_t prox = 1;
    while (prox < pts.size() && plano(aqui, pts[prox]) < PERTO) prox++;
    if (prox >= pts.size()) {
        lua_pushnumber(L, 0), lua_pushnumber(L, 0), lua_pushnumber(L, 0);
        return 3;
    }
    double falta = plano(aqui, pts[prox]);
    for (size_t i = prox + 1; i < pts.size(); i++) falta += plano(pts[i - 1], pts[i]);
    const double dist = plano(aqui, pts[prox]);
    lua_pushnumber(L, (pts[prox].x - aqui.x) / dist);
    lua_pushnumber(L, (pts[prox].z - aqui.z) / dist);
    lua_pushnumber(L, falta);
    return 3;
}

// jogo.perto(eu, raio) -> lista dos objetos (menos eu) com o centro a ate 'raio' metros, na ordem fixa dos objetos.
int l_perto(lua_State* L) {
    Mundo& m = mundo(L);
    Objeto& eu = objeto_arg(L, 1);
    const double raio = luaL_checknumber(L, 2);
    const Vetor a = m.fisica.posicao(eu.corpo);
    lua_newtable(L);
    lua_Integer n = 0;
    for (size_t i = 0; i < m.estado.objetos.size(); i++) {
        const Objeto& o = m.estado.objetos[i];
        if (&o == &eu) continue;
        const Vetor b = m.fisica.posicao(o.corpo);
        const double dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
        if (dx * dx + dy * dy + dz * dz <= raio * raio) lua_pushinteger(L, lua_Integer(i + 1)), lua_rawseti(L, -2, ++n);
    }
    return 1;
}

// jogo.no_feixe(eu) -> true se o feixe do farol{} esta passando pelo objeto neste passo.
// Muda a partida, entao usa a matematica propria (igual em toda maquina), nao a conta do desenho.
// Vale o miolo do feixe (onde ele aparece claro), nao a beirada esmaecida. Nao olha o combustivel.
int l_no_feixe(lua_State* L) {
    Mundo& m = mundo(L);
    Objeto& o = objeto_arg(L, 1);
    const Farol& f = m.farol;
    bool dentro = false;
    if (f.existe) {
        Vetor origem = f.pos;
        for (const Objeto& x : m.estado.objetos)
            if (x.nome == f.objeto) origem = m.fisica.posicao(x.corpo);
        const Vetor p = m.fisica.posicao(o.corpo);
        const double dx = p.x - origem.x, dy = p.y - origem.y, dz = p.z - origem.z;
        const double dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        const double ang = double(m.estado.passo) * PASSO_SEGUNDOS * f.giro, ci = mat::cos(f.inclinacao);
        const double cosang = (dx * mat::cos(ang) * ci + dy * mat::sen(f.inclinacao) + dz * mat::sen(ang) * ci) / dist;
        const double beira = mat::cos(f.abertura), miolo = beira + (1 - beira) * 0.35 * 0.5;  // 0.35: como no shader
        dentro = dist > 0.001 && dist <= f.alcance && cosang >= miolo;
    }
    lua_pushboolean(L, dentro);
    return 1;
}

}  // namespace

void instalar_navegacao(lua_State* L) {
    lua_register(L, "navegacao", l_navegacao);
    lua_getglobal(L, "jogo");
    lua_pushcfunction(L, l_rumo), lua_setfield(L, -2, "rumo");
    lua_pushcfunction(L, l_perto), lua_setfield(L, -2, "perto");
    lua_pushcfunction(L, l_no_feixe), lua_setfield(L, -2, "no_feixe");
    lua_pop(L, 1);
}
