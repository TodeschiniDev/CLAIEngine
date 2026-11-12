// Vocabulario de objetos: caixa{}, esfera{}, chao{}, semente() na fase; jogo.criar/destruir/achar/passo.
#include "lua_apoio.h"
#include <string>

void ler_valores(lua_State* L, Objeto& o);  // lua_valores.cpp

namespace {

// --- vocabulario da fase ---
// Le a tabela no indice 1: { nome, x, y, z, tamanho|raio, cor, comportamento, parado }.
Objeto ler_objeto(lua_State* L, Forma f, const char* exemplo, bool nome_obrigatorio) {
    luaL_checktype(L, 1, LUA_TTABLE);
    Objeto o;
    lua_getfield(L, 1, "nome");
    if (lua_isstring(L, -1)) o.nome = lua_tostring(L, -1);
    else if (nome_obrigatorio) luaL_error(L, "objeto sem nome. Exemplo: %s", exemplo);
    lua_getfield(L, 1, "comportamento");
    if (lua_isstring(L, -1)) o.comportamento = lua_tostring(L, -1);
    lua_getfield(L, 1, "parado");
    o.movel = !lua_toboolean(L, -1);
    lua_pop(L, 3);
    o.forma = f;
    if (f == Forma::esfera) o.cor[0] = 0.85f, o.cor[1] = 0.85f, o.cor[2] = 0.9f;
    else o.cor[0] = 0.8f, o.cor[1] = 0.55f, o.cor[2] = 0.3f;
    ler_cor(L, o.cor);
    o.meia_altura = campo_num(L, f == Forma::esfera ? "raio" : "tamanho", 0.5);
    if (o.meia_altura <= 0) luaL_error(L, "'%s' precisa ser maior que zero", f == Forma::esfera ? "raio" : "tamanho");
    o.origem = {campo_num(L, "x", 0), campo_num(L, "y", 0), campo_num(L, "z", 0)};
    ler_valores(L, o);
    return o;
}

// Erro do C++ vira erro do Lua (com arquivo e linha), em vez de atravessar o Lua.
void adicionar_ou_erro(lua_State* L, Mundo& m, const Objeto& o) {
    std::string erro;
    try {
        adicionar(m, o);
    } catch (const std::exception& e) {
        erro = e.what();
    }
    if (!erro.empty()) luaL_error(L, "%s", erro.c_str());
}

int criar_objeto(lua_State* L, Forma f, const char* exemplo) {
    Mundo& m = mundo(L);
    if (!m.carregando)
        luaL_error(L, "durante a partida, crie com jogo.criar(\"%s\", { ... })", f == Forma::esfera ? "esfera" : "caixa");
    adicionar_ou_erro(L, m, ler_objeto(L, f, exemplo, true));
    return 0;
}

int l_caixa(lua_State* L) { return criar_objeto(L, Forma::caixa, "caixa { nome = \"c1\", y = 5, tamanho = 0.5 }"); }
int l_esfera(lua_State* L) { return criar_objeto(L, Forma::esfera, "esfera { nome = \"bola\", y = 5, raio = 0.5 }"); }

int l_chao(lua_State* L) {
    Objeto o;
    o.nome = "chao";
    o.meia_altura = 50, o.origem = {0, -50, 0}, o.movel = false;  // topo em y = 0
    o.cor[0] = 0.45f, o.cor[1] = 0.6f, o.cor[2] = 0.4f;
    if (lua_istable(L, 1)) ler_cor(L, o.cor);
    adicionar_ou_erro(L, mundo(L), o);
    return 0;
}

// jogo.criar("caixa" | "esfera", { ... }) -> nome. Na partida, o objeto nasce no fim do passo.
int l_criar(lua_State* L) {
    std::string tipo = luaL_checkstring(L, 1);
    if (tipo != "caixa" && tipo != "esfera") luaL_error(L, "jogo.criar aceita \"caixa\" ou \"esfera\", veio \"%s\"", tipo.c_str());
    luaL_checktype(L, 2, LUA_TTABLE);
    lua_remove(L, 1);
    Forma f = tipo == "esfera" ? Forma::esfera : Forma::caixa;
    Objeto o = ler_objeto(L, f, "jogo.criar(\"caixa\", { x = 1, y = 5 })", false);
    Mundo& m = mundo(L);
    m.estado.criados++;
    if (o.nome.empty()) o.nome = tipo + "_" + std::to_string(m.estado.criados);
    if (m.carregando) {
        adicionar_ou_erro(L, m, o);
    } else {
        bool repetido = achar(m, o.nome) != nullptr;
        for (const Objeto& p : m.a_criar) repetido = repetido || p.nome == o.nome;
        if (repetido) luaL_error(L, "ja existe um objeto chamado '%s'", o.nome.c_str());
        m.a_criar.push_back(o);
    }
    lua_pushstring(L, o.nome.c_str());
    return 1;
}

// jogo.destruir(eu): o objeto some no fim do passo.
int l_destruir(lua_State* L) {
    Mundo& m = mundo(L);
    const std::string nome = objeto_arg(L, 1).nome;
    for (const std::string& n : m.a_destruir)
        if (n == nome) return 0;
    m.a_destruir.push_back(nome);
    return 0;
}

// jogo.passo() -> numero do passo atual da partida.
int l_passo(lua_State* L) {
    lua_pushinteger(L, lua_Integer(mundo(L).estado.passo));
    return 1;
}

// jogo.achar(nome) -> numero do objeto, ou nil.
int l_achar(lua_State* L) {
    Mundo& m = mundo(L);
    const char* nome = luaL_checkstring(L, 1);
    for (size_t i = 0; i < m.estado.objetos.size(); i++)
        if (m.estado.objetos[i].nome == nome) {
            lua_pushinteger(L, lua_Integer(i + 1));
            return 1;
        }
    lua_pushnil(L);
    return 1;
}

int l_semente(lua_State* L) {
    mundo(L).estado.sorteio.s = (uint64_t)luaL_checkinteger(L, 1);
    return 0;
}

}  // namespace

// Registra o vocabulario (antes de trancar as tabelas).
void instalar_objetos(lua_State* L) {
    lua_register(L, "caixa", l_caixa);
    lua_register(L, "esfera", l_esfera);
    lua_register(L, "chao", l_chao);
    lua_register(L, "semente", l_semente);
    lua_getglobal(L, "jogo");
    const luaL_Reg api[] = {{"criar", l_criar}, {"destruir", l_destruir}, {"achar", l_achar}, {"passo", l_passo}};
    for (const luaL_Reg& r : api) lua_pushcfunction(L, r.func), lua_setfield(L, -2, r.name);
    lua_pop(L, 1);
}
