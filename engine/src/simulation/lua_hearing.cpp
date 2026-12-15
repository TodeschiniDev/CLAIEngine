// What a sound goes through and what feet walk on: game.walls(), game.ground().
#include "hearing.h"
#include "lua_support.h"
#include "road.h"
#include <cmath>

int walls_between(const World& w, Vector3 a, Vector3 b) {
    constexpr double END = 0.25, THICK = 0.4;
    const double d[3] = {b.x - a.x, b.y - a.y, b.z - a.z}, far = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (far <= 2 * END) return 0;
    const double u[3] = {d[0] / far, d[1] / far, d[2] / far};
    int n = 0;
    for (double from = END; n < 3 && from < far - END;) {
        Vector3 at;
        float normal[3];
        uint32_t body;
        const Vector3 p{a.x + u[0] * from, a.y + u[1] * from, a.z + u[2] * from}, q{b.x - u[0] * END, b.y - u[1] * END, b.z - u[2] * END};
        if (!w.physics.surface(p, q, at, normal, body)) break;
        n++;
        from = (at.x - a.x) * u[0] + (at.y - a.y) * u[1] + (at.z - a.z) * u[2] + THICK;
    }
    return n;
}

std::string ground_under(const World& w, const Object& o) {
    const Vector3 p = w.physics.position(o.body), below{p.x, p.y - o.half_height - 0.3, p.z};
    Vector3 at;
    float normal[3];
    uint32_t body;
    if (!w.physics.surface(p, below, at, normal, body)) return "";
    for (const Object& x : w.state.objects)
        if (x.body == body) return x.archetype.empty() ? x.name : x.archetype;
    return w.terrain.roads && on_road(*w.terrain.roads, p.x, p.z) ? "road" : "terrain";
}

namespace {

// game.walls(x1, y1, z1, x2, y2, z2): how many still things between (0 to 3).
int l_walls(lua_State* L) {
    double v[6];
    for (int i = 0; i < 6; i++) v[i] = luaL_checknumber(L, i + 1);
    return lua_pushinteger(L, walls_between(world(L), {v[0], v[1], v[2]}, {v[3], v[4], v[5]})), 1;
}

// game.ground(o): what it stands on ("road", "terrain", a piece's archetype; "" in the air).
int l_ground(lua_State* L) { return lua_pushstring(L, ground_under(world(L), object_arg(L, 1)).c_str()), 1; }

}  // namespace

void install_hearing(lua_State* L) {
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_walls), lua_setfield(L, -2, "walls");
    lua_pushcfunction(L, l_ground), lua_setfield(L, -2, "ground");
    lua_pop(L, 1);
}
