#include "script.h"
#include "lua_apoio.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

// Lua compilado como C++ (ver CMakeLists): sem extern "C".
#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

void instalar_matematica(lua_State* L);

void instalar_objetos(lua_State* L);
void instalar_ambiente(lua_State* L);
void instalar_navegacao(lua_State* L);
void instalar_valores(lua_State* L);
void instalar_som(lua_State* L);
void instalar_partida(lua_State* L);

namespace {

const char* CHAVE_COMPORTAMENTOS = "clai.comportamentos";

// Comportamento sem estado: so pode usar de fora _ENV e outras funcoes que tambem obedecem.
void checar_sem_estado(lua_State* L, int idx, const char* nome, int profundidade) {
    if (profundidade > 20) return;
    for (int i = 1;; i++) {
        const char* var = lua_getupvalue(L, idx, i);
        if (!var) break;
        bool ok = std::string(var) == "_ENV";
        if (!ok && lua_isfunction(L, -1)) {
            checar_sem_estado(L, lua_gettop(L), nome, profundidade + 1);
            ok = true;
        }
        lua_pop(L, 1);
        if (!ok)
            luaL_error(L, "comportamento '%s' usa a variavel '%s' de fora dele. O Lua nao guarda estado: "
                          "guarde dados nos valores do objeto (jogo.definir), ou use 'local %s <const> = ...' para constantes",
                       nome, var, var);
    }
}

int l_comportamento(lua_State* L) {
    const char* nome = luaL_checkstring(L, 1);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    checar_sem_estado(L, 2, nome, 0);
    lua_getfield(L, LUA_REGISTRYINDEX, CHAVE_COMPORTAMENTOS);
    lua_pushvalue(L, 2);
    lua_setfield(L, -2, nome);
    return 0;
}

// --- API do jogo para os comportamentos ---
int l_posicao(lua_State* L) { return empilhar(L, mundo(L).fisica.posicao(objeto_arg(L, 1).corpo)); }
int l_velocidade(lua_State* L) { return empilhar(L, mundo(L).fisica.velocidade(objeto_arg(L, 1).corpo)); }
int l_impulso(lua_State* L) {
    uint32_t c = objeto_arg(L, 1).corpo;
    mundo(L).fisica.impulso(c, {luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)});
    return 0;
}
// jogo.posicionar(eu, x, y, z): leva o objeto para la, parado.
int l_posicionar(lua_State* L) {
    uint32_t c = objeto_arg(L, 1).corpo;
    mundo(L).fisica.posicionar(c, {luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)});
    return 0;
}
int l_no_chao(lua_State* L) {
    Objeto& o = objeto_arg(L, 1);
    lua_pushboolean(L, mundo(L).fisica.apoiado(o.corpo, o.meia_altura));
    return 1;
}
int l_nome(lua_State* L) {
    lua_pushstring(L, objeto_arg(L, 1).nome.c_str());
    return 1;
}
// Comando do jogador neste passo (texto) ou nil.
int l_comando(lua_State* L) {
    lua_Integer jogador = luaL_checkinteger(L, 1);
    for (const Entrada& e : mundo(L).estado.entradas)
        if (e.jogador == jogador) {
            lua_pushstring(L, e.comando.c_str());
            return 1;
        }
    lua_pushnil(L);
    return 1;
}
int l_registrar(lua_State* L) {
    Mundo& m = mundo(L);
    m.registro.anotar(m.estado.passo, luaL_checkstring(L, 1));
    return 0;
}
int l_sorteio(lua_State* L) {
    lua_pushnumber(L, mundo(L).estado.sorteio.real01());
    return 1;
}

int l_global_nova(lua_State* L) {
    const char* nome = lua_tostring(L, 2);
    return luaL_error(L, "variavel global '%s' nao e permitida: o Lua nao guarda estado. "
                         "Use 'local %s' dentro da funcao, ou guarde o dado num componente",
                      nome ? nome : "?", nome ? nome : "x");
}

// Tranca uma tabela contra chaves novas (e contra trocar a metatabela).
void trancar(lua_State* L, int idx) {
    idx = lua_absindex(L, idx);
    lua_newtable(L);
    lua_pushcfunction(L, l_global_nova);
    lua_setfield(L, -2, "__newindex");
    lua_pushstring(L, "trancada");
    lua_setfield(L, -2, "__metatable");
    lua_setmetatable(L, idx);
}

void abrir(lua_State* L, const char* nome, lua_CFunction f) {
    luaL_requiref(L, nome, f, 1);
    lua_pop(L, 1);
}

void definir(lua_State* L, const char* tabela, const char* campo, lua_CFunction f) {
    lua_getglobal(L, tabela);
    if (f) lua_pushcfunction(L, f);
    else lua_pushnil(L);
    lua_setfield(L, -2, campo);
    lua_pop(L, 1);
}

}  // namespace

Scripts::Scripts() : L(luaL_newstate()) {
    abrir(L, LUA_GNAME, luaopen_base);
    abrir(L, LUA_STRLIBNAME, luaopen_string);
    abrir(L, LUA_TABLIBNAME, luaopen_table);
    abrir(L, LUA_MATHLIBNAME, luaopen_math);
    abrir(L, LUA_UTF8LIBNAME, luaopen_utf8);
    // Fora: os, io, package, debug e corrotinas (corrotina guarda estado que nao da para copiar).
    for (const char* f : {"dofile", "loadfile", "load", "collectgarbage", "print", "rawset"}) definir(L, "_G", f, nullptr);
    instalar_matematica(L);  // lua_matematica.cpp

    static const luaL_Reg api[] = {{"posicao", l_posicao}, {"velocidade", l_velocidade}, {"impulso", l_impulso},
                                   {"no_chao", l_no_chao},  {"nome", l_nome},             {"sorteio", l_sorteio},
                                   {"comando", l_comando},  {"registrar", l_registrar},   {"posicionar", l_posicionar},
                                   {nullptr, nullptr}};
    luaL_newlib(L, api);
    lua_setglobal(L, "jogo");
    instalar_objetos(L);  // lua_objetos.cpp
    instalar_ambiente(L);  // lua_ambiente.cpp
    instalar_navegacao(L);  // lua_navegacao.cpp
    instalar_valores(L);  // lua_valores.cpp
    instalar_som(L);  // lua_som.cpp
    instalar_partida(L);  // lua_partida.cpp
    lua_register(L, "comportamento", l_comportamento);
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, CHAVE_COMPORTAMENTOS);

    for (const char* t : {"jogo", "math", "string", "table", "utf8"}) {
        lua_getglobal(L, t);
        trancar(L, -1);
        lua_pop(L, 1);
    }
    lua_pushglobaltable(L);
    trancar(L, -1);
    lua_pop(L, 1);
}

Scripts::~Scripts() { lua_close(L); }

void Scripts::rodar_texto(const std::string& codigo, const std::string& nome, Mundo& m) {
    *static_cast<Mundo**>(lua_getextraspace(L)) = &m;
    std::string rotulo = "@" + nome;
    if (luaL_loadbuffer(L, codigo.data(), codigo.size(), rotulo.c_str()) != LUA_OK || lua_pcall(L, 0, 0, 0) != LUA_OK) {
        std::string erro = lua_tostring(L, -1);
        lua_pop(L, 1);
        throw std::runtime_error(erro);
    }
}

void Scripts::rodar_arquivo(const std::string& caminho, Mundo& m) {
    std::ifstream f(caminho, std::ios::binary);
    if (!f) throw std::runtime_error("arquivo nao encontrado: " + caminho);
    std::stringstream ss;
    ss << f.rdbuf();
    rodar_texto(ss.str(), caminho.substr(caminho.find_last_of("/\\") + 1), m);
}

void Scripts::executar(Mundo& m) {
    *static_cast<Mundo**>(lua_getextraspace(L)) = &m;
    lua_getfield(L, LUA_REGISTRYINDEX, CHAVE_COMPORTAMENTOS);
    for (size_t i = 0; i < m.estado.objetos.size(); i++) {
        const std::string& c = m.estado.objetos[i].comportamento;
        if (c.empty()) continue;
        if (lua_getfield(L, -1, c.c_str()) != LUA_TFUNCTION) {
            lua_pop(L, 2);
            throw std::runtime_error("objeto '" + m.estado.objetos[i].nome + "' pede o comportamento '" + c +
                                     "', que nao foi definido com comportamento(\"" + c + "\", function(eu) ... end)");
        }
        lua_pushinteger(L, lua_Integer(i + 1));
        if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
            std::string erro = lua_tostring(L, -1);
            lua_pop(L, 2);
            throw std::runtime_error(erro);
        }
    }
    lua_pop(L, 1);
}

void passo(Scripts& s, Mundo& m) {
    s.executar(m);
    aplicar_pedidos(m);
    m.fisica.passo(PASSO_SEGUNDOS);
    m.estado.passo++;
}
