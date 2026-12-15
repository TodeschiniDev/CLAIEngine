// The owner's test tools, declared by the game: test_switch{} and gizmo{} in the level, game.switch() in behaviors.
#include "lua_support.h"
#include <cstdlib>

namespace {

int l_test_switch(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "test_switch{} so pode aparecer ao carregar a fase");
    luaL_checktype(L, 1, LUA_TTABLE);
    TestSwitch s;
    s.name = field_text(L, "name"), s.text = field_text(L, "text"), s.key = field_text(L, "key");
    s.view = lua_getfield(L, 1, "view") != LUA_TNIL && lua_toboolean(L, -1);
    lua_pop(L, 1);
    if (s.name.empty() || s.text.empty())
        luaL_error(L, "test_switch{} precisa de name e text. Exemplo: test_switch { name = \"FREEZE\", text = \"Congelar soldados\", key = \"F5\" }");
    if (!s.key.empty() && (s.key.size() < 2 || s.key[0] != 'F' || std::atoi(s.key.c_str() + 1) < 5 || std::atoi(s.key.c_str() + 1) > 8))
        luaL_error(L, "test_switch{}: key vai de F5 a F8 (as outras teclas F sao da engine)");
    for (const TestSwitch& t : m.test_switches)
        if (t.name == s.name) luaL_error(L, "test_switch{}: '%s' aparece duas vezes", s.name.c_str());
    m.test_switches.push_back(s);
    return 0;
}

int l_gizmo(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "gizmo{} so pode aparecer ao carregar a fase");
    luaL_checktype(L, 1, LUA_TTABLE);
    Gizmo g;
    g.on = field_text(L, "switch"), g.shape = field_text(L, "shape", "circle"), g.behavior = field_text(L, "behavior");
    g.range = field_text(L, "range"), g.angle = field_text(L, "angle"), g.facing = field_text(L, "facing", "facing");
    g.x = field_text(L, "x"), g.y = field_text(L, "y"), g.z = field_text(L, "z");
    if (lua_getfield(L, 1, "speed") == LUA_TTABLE)
        for (int i = 0; i < 3; i++) {
            lua_rawgeti(L, -1, i + 1);
            if (lua_isstring(L, -1)) (i == 0 ? g.vx : i == 1 ? g.vy : g.vz) = lua_tostring(L, -1);
            lua_pop(L, 1);
        }
    lua_pop(L, 1);
    float c[3] = {g.color[0], g.color[1], g.color[2]};
    read_color(L, c);
    g.color = {c[0], c[1], c[2]};
    if (g.behavior.empty() || g.range.empty())
        luaL_error(L, "gizmo{} precisa de behavior e range. Exemplo: gizmo { switch = \"SHOW_NOISE\", shape = \"circle\", behavior = \"player\", range = \"noise\" }");
    if (g.shape != "circle" && g.shape != "ring" && g.shape != "cone" && g.shape != "arc") luaL_error(L, "gizmo{}: shape e \"circle\", \"ring\", \"cone\" ou \"arc\"");
    if (g.shape == "arc" && (g.x.empty() || g.y.empty() || g.z.empty() || g.vz.empty()))
        luaL_error(L, "gizmo{}: arc precisa de x, y, z e speed = { \"vx\", \"vy\", \"vz\" }");
    if (g.shape == "cone" && g.angle.empty()) luaL_error(L, "gizmo{}: cone precisa de angle (valor em graus para cada lado)");
    m.gizmos.push_back(g);
    return 0;
}

// game.switch("FREEZE"): is that test switch on?
int l_switch(lua_State* L) {
    const World& m = world(L);
    auto it = m.state.switches.find(luaL_checkstring(L, 1));
    lua_pushboolean(L, it != m.state.switches.end() && it->second);
    return 1;
}

}  // namespace

void install_testing(lua_State* L) {
    lua_register(L, "test_switch", l_test_switch);
    lua_register(L, "gizmo", l_gizmo);
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_switch), lua_setfield(L, -2, "switch");
    lua_pop(L, 1);
}
