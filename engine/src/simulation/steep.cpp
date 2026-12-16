// Ground too steep to go up (steep{}): one number for the player, the soldiers' paths and the marks on the ground.
#include "detmath.h"
#include "lua_support.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>

namespace {

double tuned(const World& w, const std::string& name, double none) {
    auto v = w.tuning.find(name);
    return name.empty() || v == w.tuning.end() || v->second.text ? none : v->second.number;
}

int l_steep(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "steep{} so pode aparecer ao carregar a fase");
    luaL_checktype(L, 1, LUA_TTABLE);
    m.steep = {field_text(L, "max"), field_text(L, "marks"), field_text(L, "behavior", "player")};
    if (m.steep.max.empty()) luaL_error(L, "steep{} precisa de max, o nome de um tunable{} em graus. Exemplo: steep { max = \"MAX_SLOPE\" }");
    return 0;
}

// game.steep(x, z) -> ux, uz, how: the way up (length 1) and how steep, up to 1 = not to be climbed; nil where it is easy.
int l_too_steep(lua_State* L) {
    double ux, uz;
    const double x = luaL_checknumber(L, 1), z = luaL_checknumber(L, 2);
    double how = steepness(world(L), x, z, ux, uz), a, b;
    constexpr double EDGE = 0.4;  // the rim of a bank is forgiven: who turns at its corner by the path does not stop there
    for (const auto& d : {Vector3{EDGE, 0, 0}, Vector3{-EDGE, 0, 0}, Vector3{0, 0, EDGE}, Vector3{0, 0, -EDGE}})
        if (how > 0) how = std::min(how, steepness(world(L), x + d.x, z + d.z, a, b));
    if (how <= 0) return 0;
    return lua_pushnumber(L, ux), lua_pushnumber(L, uz), lua_pushnumber(L, how), 3;
}

}  // namespace

double steepest(const World& w) { return tuned(w, w.steep.max, 90); }

double steepness(const World& w, double x, double z, double& ux, double& uz) {
    const double most = steepest(w);
    if (!w.terrain.enabled || most >= 89.9) return 0;
    constexpr double R = 0.5;  // over 1 m: a curb or a bump is not a slope
    const double dx = (terrain_height(w.terrain, x + R, z) - terrain_height(w.terrain, x - R, z)) / (2 * R);
    const double dz = (terrain_height(w.terrain, x, z + R) - terrain_height(w.terrain, x, z - R)) / (2 * R);
    const double up = std::sqrt(dx * dx + dz * dz);
    auto slope = [](double degrees) {
        const double a = degrees * 3.14159265358979323846 / 180;
        return mat::sin(a) / mat::cos(a);
    };
    const double easy = slope(most - STEEP_EASE), limit = slope(most);
    if (up <= easy) return 0;
    ux = dx / up, uz = dz / up;
    return std::min(1.0, (up - easy) / (limit - easy));
}

bool too_steep(const World& w, double x, double z, double& ux, double& uz) { return steepness(w, x, z, ux, uz) >= 1; }

void install_steep(lua_State* L) {
    lua_register(L, "steep", l_steep);
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_too_steep), lua_setfield(L, -2, "steep");
    lua_pop(L, 1);
}
