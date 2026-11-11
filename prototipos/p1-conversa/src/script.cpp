#include "script.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

// Lua compilado como C++ (ver CMakeLists): sem extern "C".
#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

namespace {

const char* CHAVE_COMPORTAMENTOS = "clai.comportamentos";

Estado& estado(lua_State* L) { return **static_cast<Estado**>(lua_getextraspace(L)); }

Objeto& objeto_arg(lua_State* L, int i) {
    Estado& e = estado(L);
    lua_Integer n = luaL_checkinteger(L, i);
    if (n < 1 || n > (lua_Integer)e.objetos.size())
        luaL_error(L, "objeto %d nao existe (ha %d objetos)", (int)n, (int)e.objetos.size());
    return e.objetos[size_t(n - 1)];
}

double campo_num(lua_State* L, const char* nome) {
    lua_getfield(L, 1, nome);
    double v = lua_isnil(L, -1) ? 0.0 : luaL_checknumber(L, -1);
    lua_pop(L, 1);
    return v;
}

// --- vocabulario da fase ---
int l_objeto(lua_State* L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    Objeto o;
    lua_getfield(L, 1, "nome");
    if (!lua_isstring(L, -1)) luaL_error(L, "objeto sem nome. Exemplo: objeto { nome = \"bolinha\", y = 10 }");
    o.nome = lua_tostring(L, -1);
    lua_getfield(L, 1, "comportamento");
    if (lua_isstring(L, -1)) o.comportamento = lua_tostring(L, -1);
    lua_pop(L, 2);
    o.corpo = {campo_num(L, "x"), campo_num(L, "y"), campo_num(L, "vx"), campo_num(L, "vy")};
    estado(L).objetos.push_back(o);
    return 0;
}

int l_semente(lua_State* L) {
    estado(L).sorteio.s = (uint64_t)luaL_checkinteger(L, 1);
    return 0;
}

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
                          "guarde dados nos componentes do objeto, ou use 'local %s <const> = ...' para constantes",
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
int l_posicao(lua_State* L) {
    Corpo& c = objeto_arg(L, 1).corpo;
    lua_pushnumber(L, c.x);
    lua_pushnumber(L, c.y);
    return 2;
}
int l_velocidade(lua_State* L) {
    Corpo& c = objeto_arg(L, 1).corpo;
    lua_pushnumber(L, c.vx);
    lua_pushnumber(L, c.vy);
    return 2;
}
int l_impulso(lua_State* L) {
    Corpo& c = objeto_arg(L, 1).corpo;
    c.vx += luaL_checknumber(L, 2);
    c.vy += luaL_checknumber(L, 3);
    return 0;
}
int l_no_chao(lua_State* L) {
    lua_pushboolean(L, no_chao(objeto_arg(L, 1).corpo));
    return 1;
}
int l_nome(lua_State* L) {
    lua_pushstring(L, objeto_arg(L, 1).nome.c_str());
    return 1;
}
int l_sorteio(lua_State* L) {
    lua_pushnumber(L, estado(L).sorteio.real01());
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

void apagar(lua_State* L, const char* tabela, const char* campo) {
    lua_getglobal(L, tabela);
    lua_pushnil(L);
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
    for (const char* f : {"dofile", "loadfile", "load", "collectgarbage", "print", "rawset"}) apagar(L, "_G", f);
    apagar(L, "math", "random");
    apagar(L, "math", "randomseed");

    static const luaL_Reg api[] = {{"posicao", l_posicao}, {"velocidade", l_velocidade}, {"impulso", l_impulso},
                                   {"no_chao", l_no_chao},  {"nome", l_nome},             {"sorteio", l_sorteio},
                                   {nullptr, nullptr}};
    luaL_newlib(L, api);
    lua_setglobal(L, "jogo");
    lua_register(L, "objeto", l_objeto);
    lua_register(L, "semente", l_semente);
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

void Scripts::rodar_texto(const std::string& codigo, const std::string& nome, Estado& e) {
    *static_cast<Estado**>(lua_getextraspace(L)) = &e;
    std::string rotulo = "@" + nome;
    if (luaL_loadbuffer(L, codigo.data(), codigo.size(), rotulo.c_str()) != LUA_OK || lua_pcall(L, 0, 0, 0) != LUA_OK) {
        std::string erro = lua_tostring(L, -1);
        lua_pop(L, 1);
        throw std::runtime_error(erro);
    }
}

void Scripts::rodar_arquivo(const std::string& caminho, Estado& e) {
    std::ifstream f(caminho, std::ios::binary);
    if (!f) throw std::runtime_error("arquivo nao encontrado: " + caminho);
    std::stringstream ss;
    ss << f.rdbuf();
    std::string nome = caminho.substr(caminho.find_last_of("/\\") + 1);
    rodar_texto(ss.str(), nome, e);
}

void Scripts::executar(Estado& e) {
    *static_cast<Estado**>(lua_getextraspace(L)) = &e;
    lua_getfield(L, LUA_REGISTRYINDEX, CHAVE_COMPORTAMENTOS);
    for (size_t i = 0; i < e.objetos.size(); i++) {
        const std::string& c = e.objetos[i].comportamento;
        if (c.empty()) continue;
        if (lua_getfield(L, -1, c.c_str()) != LUA_TFUNCTION) {
            lua_pop(L, 2);
            throw std::runtime_error("objeto '" + e.objetos[i].nome + "' pede o comportamento '" + c +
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

void passo(Scripts& s, Estado& e) {
    s.executar(e);
    fisica(e);
}
