#include "script.h"
#include "lua_support.h"
#include "gates.h"
#include "water.h"
#include "bumps.h"
#include "invasion.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

// Lua compilado como C++ (ver CMakeLists): sem extern "C".
#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

void install_math(lua_State* L);

void install_objects(lua_State* L);
void install_environment(lua_State* L);
void install_navigation(lua_State* L);
void install_steep(lua_State* L);
void install_gates(lua_State* L);
void install_values(lua_State* L);
void install_sound(lua_State* L);
void install_match(lua_State* L);
void install_terrain(lua_State* L);
void install_editing(lua_State* L);
void install_patrol(lua_State* L);
void install_probe(lua_State* L);
void install_use(lua_State* L);  // lua_use.cpp
void install_testing(lua_State* L);
void install_lamps(lua_State* L);
void install_hearing(lua_State* L);
void install_hud(lua_State* L);

namespace {

const char* BEHAVIORS_KEY = "clai.comportamentos";

// Stateless behavior: may only use _ENV, other functions that also comply, and what use() returns.
void check_stateless(lua_State* L, int idx, const char* name, int ensure_depth) {
    if (ensure_depth > 20) return;
    for (int i = 1;; i++) {
        const char* var = lua_getupvalue(L, idx, i);
        if (!var) break;
        bool ok = std::string(var) == "_ENV";
        if (!ok && lua_isfunction(L, -1)) {
            check_stateless(L, lua_gettop(L), name, ensure_depth + 1);
            ok = true;
        }
        if (!ok && luaL_getmetafield(L, -1, "used") == LUA_TTABLE) {  // what use() gave: only functions and constants inside
            const int top = lua_gettop(L);
            for (lua_pushnil(L); lua_next(L, top); lua_pop(L, 1))
                if (lua_isfunction(L, -1)) check_stateless(L, lua_gettop(L), name, ensure_depth + 1);
            lua_pop(L, 1);
            ok = true;
        }
        lua_pop(L, 1);
        if (!ok)
            luaL_error(L, "comportamento '%s' usa a variavel '%s' de fora dele. O Lua nao guarda estado: "
                          "guarde dados nos valores do objeto (game.set), ou use 'local %s <const> = ...' para constantes",
                       name, var, var);
    }
}

int l_behavior(lua_State* L) {
    const char* name = luaL_checkstring(L, 1);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    check_stateless(L, 2, name, 0);
    lua_getfield(L, LUA_REGISTRYINDEX, BEHAVIORS_KEY);
    lua_pushvalue(L, 2);
    lua_setfield(L, -2, name);
    world(L).behaviors.insert(name);
    return 0;
}

// --- Game API for behaviors ---
int l_position(lua_State* L) { return push_vector(L, world(L).physics.position(object_arg(L, 1).body)); }
int l_velocity(lua_State* L) { return push_vector(L, world(L).physics.velocity(object_arg(L, 1).body)); }
int l_impulse(lua_State* L) {
    uint32_t c = object_arg(L, 1).body;
    world(L).physics.impulse(c, {luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)});
    return 0;
}
// game.place(eu, x, y, z): leva o objeto para la, parado.
int l_place(lua_State* L) {
    uint32_t c = object_arg(L, 1).body;
    world(L).physics.place(c, {luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)});
    return 0;
}
int l_on_ground(lua_State* L) {
    Object& o = object_arg(L, 1);
    lua_pushboolean(L, world(L).physics.grounded(o.body, o.half_height));
    return 1;
}
int l_name(lua_State* L) {
    lua_pushstring(L, object_arg(L, 1).name.c_str());
    return 1;
}
// Comando do jogador neste passo (texto) ou nil.
int l_command(lua_State* L) {
    lua_Integer player = luaL_checkinteger(L, 1);
    for (const InputEntry& e : world(L).state.inputs)
        if (e.player == player && e.command.rfind("aim ", 0) != 0 && e.command.rfind("toss ", 0) != 0) {  // held ones: game.aim, game.toss
            lua_pushstring(L, e.command.c_str());
            return 1;
        }
    lua_pushnil(L);
    return 1;
}
int l_log_event(lua_State* L) {
    World& m = world(L);
    m.events.add(m.state.step, luaL_checkstring(L, 1));
    return 0;
}
int l_random(lua_State* L) {
    lua_pushnumber(L, world(L).state.rng.real01());
    return 1;
}

int l_new_global(lua_State* L) {
    const char* name = lua_tostring(L, 2);
    return luaL_error(L, "variavel global '%s' nao e permitida: o Lua nao guarda estado. "
                         "Use 'local %s' dentro da funcao, ou guarde o dado num componente",
                      name ? name : "?", name ? name : "x");
}

// Tranca uma tabela contra chaves novas (e contra trocar a metatabela).
void lock_table(lua_State* L, int idx) {
    idx = lua_absindex(L, idx);
    lua_newtable(L);
    lua_pushcfunction(L, l_new_global);
    lua_setfield(L, -2, "__newindex");
    lua_pushstring(L, "trancada");
    lua_setfield(L, -2, "__metatable");
    lua_setmetatable(L, idx);
}

void open(lua_State* L, const char* name, lua_CFunction f) {
    luaL_requiref(L, name, f, 1);
    lua_pop(L, 1);
}

void set(lua_State* L, const char* table, const char* field, lua_CFunction f) {
    lua_getglobal(L, table);
    if (f) lua_pushcfunction(L, f);
    else lua_pushnil(L);
    lua_setfield(L, -2, field);
    lua_pop(L, 1);
}

}  // namespace

Scripts::Scripts() : L(luaL_newstate()) {
    open(L, LUA_GNAME, luaopen_base);
    open(L, LUA_STRLIBNAME, luaopen_string);
    open(L, LUA_TABLIBNAME, luaopen_table);
    open(L, LUA_MATHLIBNAME, luaopen_math);
    open(L, LUA_UTF8LIBNAME, luaopen_utf8);
    // Removed: os, io, package, debug, coroutines (a coroutine holds state that can't be copied).
    for (const char* f : {"dofile", "loadfile", "load", "collectgarbage", "print", "rawset"}) set(L, "_G", f, nullptr);
    install_math(L);  // lua_math.cpp

    static const luaL_Reg api[] = {{"position", l_position}, {"velocity", l_velocity}, {"impulse", l_impulse},
                                   {"on_ground", l_on_ground},  {"name", l_name},             {"random", l_random},
                                   {"command", l_command},  {"log", l_log_event},   {"place", l_place},
                                   {nullptr, nullptr}};
    luaL_newlib(L, api);
    lua_setglobal(L, "game");
    install_objects(L);  // lua_objects.cpp
    install_environment(L);  // lua_environment.cpp
    install_navigation(L);  // lua_navigation.cpp
    install_steep(L);       // steep.cpp
    install_gates(L);       // gates.cpp
    install_values(L);  // lua_values.cpp
    install_sound(L);  // lua_sound.cpp
    install_match(L);  // lua_match.cpp
    install_terrain(L);  // lua_terrain.cpp
    install_editing(L);  // lua_editing.cpp
    install_patrol(L);   // lua_patrol.cpp
    install_probe(L);    // lua_probe.cpp
    install_use(L);      // lua_use.cpp
    install_testing(L);  // lua_testing.cpp
    install_lamps(L);    // lua_lamps.cpp
    install_hearing(L);  // lua_hearing.cpp
    install_hud(L);      // lua_hud.cpp
    lua_register(L, "behavior", l_behavior);
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, BEHAVIORS_KEY);

    for (const char* t : {"game", "math", "string", "table", "utf8"}) {
        lua_getglobal(L, t);
        lock_table(L, -1);
        lua_pop(L, 1);
    }
    lua_pushglobaltable(L);
    lock_table(L, -1);
    lua_pop(L, 1);
}

Scripts::~Scripts() { lua_close(L); }

void Scripts::run_text(const std::string& source, const std::string& name, World& m) {
    *static_cast<World**>(lua_getextraspace(L)) = &m;
    std::string label = "@" + name;
    if (luaL_loadbuffer(L, source.data(), source.size(), label.c_str()) != LUA_OK || lua_pcall(L, 0, 0, 0) != LUA_OK) {
        std::string error = lua_tostring(L, -1);
        lua_pop(L, 1);
        throw std::runtime_error(error);
    }
}

void Scripts::run(World& m) {
    *static_cast<World**>(lua_getextraspace(L)) = &m;
    lua_getfield(L, LUA_REGISTRYINDEX, BEHAVIORS_KEY);
    for (size_t i = 0; i < m.state.objects.size(); i++) {
        const std::string& c = m.state.objects[i].behavior;
        if (c.empty()) continue;
        if (lua_getfield(L, -1, c.c_str()) != LUA_TFUNCTION) {
            lua_pop(L, 2);
            throw std::runtime_error("objeto '" + m.state.objects[i].name + "' pede o comportamento '" + c +
                                     "', que nao foi definido com behavior(\"" + c + "\", function(eu) ... end)");
        }
        lua_pushinteger(L, lua_Integer(i + 1));
        if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
            std::string error = lua_tostring(L, -1);
            lua_pop(L, 2);
            throw std::runtime_error(error);
        }
    }
    lua_pop(L, 1);
}

void step(Scripts& s, World& m) {
    for (const InputEntry& e : m.state.inputs)  // the engine's own inputs (player -1): test switches
        if (e.player == -1 && e.command.rfind("invade ", 0) == 0) start_invasion(m, std::atoi(e.command.c_str() + 7));
        else if (e.player == -1 && e.command.rfind("switch ", 0) == 0 && !m.state.invading) { bool& on = m.state.switches[e.command.substr(7)]; on = !on; }
    sync_gates(m);
    s.run(m);
    apply_requests(m);
    update_terrain(m, false);
    wade(m);  // characters stop at waist-deep water
    const auto rising = rising_before(m);
    m.physics.step(STEP_SECONDS);
    calm_bumps(m, rising);  // a curb is climbed, not hopped
    catch_fallen(m);        // and nobody stays under the ground
    keep_inside(m);         // nor walks out of a land closed by hills
    m.state.step++;
}
