// What the editor writes in game/placed.lua: place{} (still objects) and adjust{} (archetype numbers).
#include "editing.h"
#include "fence.h"
#include "lua_support.h"
#include "terrain.h"
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace {

// place { archetype = "rock", x = 10, z = 5, y (default: the ground there), yaw = 30, box = { 1, 2, 1 }, name }
// (size = 0.5 instead of box: a cube)
int l_place(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "place{} so pode aparecer ao carregar (placed.lua)");
    luaL_checktype(L, 1, LUA_TTABLE);
    Placement p;
    p.archetype = field_text(L, "archetype");
    if (p.archetype.empty()) luaL_error(L, "place{} precisa de archetype. Exemplo: place { archetype = \"rock\", x = 10, z = 5 }");
    if (!ensure_archetype(m, p.archetype))
        luaL_error(L, "place{}: archetype '%s' nao existe na fase (nem e peca de um kit{})", p.archetype.c_str());
    p.name = field_text(L, "name", "placed_" + std::to_string(m.placed.size() + 1));
    p.x = field_num(L, "x", 0), p.z = field_num(L, "z", 0);
    p.y = field_num(L, "y", m.terrain.enabled ? terrain_height(m.terrain, p.x, p.z) : 0);
    p.yaw = field_num(L, "yaw", 0), p.group = field_text(L, "group", "");
    p.spot = field_text(L, "spot", "");
    std::istringstream paint(field_text(L, "paint", ""));  // "c04030 - - - d8d0b0 -": a color per side, - = none
    std::string color;
    for (int i = 0; i < 6 && paint >> color; i++)
        if (color != "-") p.paint[size_t(i)] = int(std::strtol(color.c_str(), nullptr, 16) & 0xFFFFFF);
    const double size = field_num(L, "size", 0.5);
    for (double& h : p.box) h = size;
    if (lua_getfield(L, 1, "box") == LUA_TTABLE)
        for (int i = 0; i < 3; i++) {
            lua_rawgeti(L, -1, i + 1);
            p.box[i] = luaL_checknumber(L, -1);
            lua_pop(L, 1);
        }
    lua_pop(L, 1);
    for (double h : p.box)
        if (h <= 0) luaL_error(L, "place{}: size e box precisam ser maiores que zero");
    std::string error;
    try {
        if (!power_point(m, p)) add_object(m, placed_object(m, p));
    } catch (const std::exception& e) {
        error = e.what();
    }
    if (!error.empty()) luaL_error(L, "%s", error.c_str());
    m.placed.push_back(p);
    return 0;
}

int l_fence(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "fence{} so pode aparecer ao carregar (placed.lua)");
    luaL_checktype(L, 1, LUA_TTABLE);
    Fence f;
    f.name = field_text(L, "name", "fence_" + std::to_string(m.fences.size() + 1)), f.kind = field_text(L, "kind", f.kind), f.height = field_num(L, "height", f.height);
    lua_getfield(L, 1, "closed"), f.closed = lua_toboolean(L, -1), lua_pop(L, 1);
    const std::string problem = read_fence(field_text(L, "points"), field_text(L, "gaps", ""), field_text(L, "gates", ""), f);
    if (!problem.empty()) luaL_error(L, "fence{}: %s", problem.c_str());
    m.fences.push_back(f);  // the blocks: after the whole file (loading.cpp)
    return 0;
}

// cables { to = { "Gerador" }, alone = { "Torre" }, poles = { "base/SM_Base_Lamp" }, height = 7, span = 25, label = "Energia" } (world.h CableRule)
int l_cables(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "cables{} so pode aparecer ao carregar");
    luaL_checktype(L, 1, LUA_TTABLE);
    CableRule c;
    for (auto [field, list] : {std::pair{"to", &c.to}, {"alone", &c.alone}, {"poles", &c.poles}}) {
        if (lua_getfield(L, 1, field) == LUA_TTABLE)
            for (lua_Integer i = 1; lua_rawgeti(L, -1, i) == LUA_TSTRING; i++, lua_pop(L, 1)) list->push_back(lua_tostring(L, -1));
        lua_settop(L, 1);
    }
    c.height = field_num(L, "height", c.height), c.span = field_num(L, "span", c.span), c.label = field_text(L, "label", c.label), c.point = field_text(L, "point", c.point);
    if (c.to.empty() || c.height < 2 || c.height > 14 || c.span < 5) luaL_error(L, "cables{}: to = { \"Predio\" }, height 2 a 14, span 5 ou mais");
    m.cables = c;
    return 0;
}

// walls { clear = 3, beside = { "Guarita" } } (world.h WallRule)
int l_walls(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "walls{} so pode aparecer ao carregar");
    luaL_checktype(L, 1, LUA_TTABLE);
    WallRule r;
    if (lua_getfield(L, 1, "beside") == LUA_TTABLE)
        for (lua_Integer i = 1; lua_rawgeti(L, -1, i) == LUA_TSTRING; i++, lua_pop(L, 1)) r.beside.push_back(lua_tostring(L, -1));
    lua_settop(L, 1);
    r.clear = field_num(L, "clear", 3);
    if (r.clear < 0 || r.clear > 30) luaL_error(L, "walls{}: clear de 0 a 30 m");
    m.walls = r;
    return 0;
}

// trade { from = "block_trunk", to = { "nature/SM_Nature_Pine_A" }, lift = 0.4, drop = { "block_pine" } }
int l_trade(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "trade{} so pode aparecer ao carregar");
    luaL_checktype(L, 1, LUA_TTABLE);
    Trade t;
    t.from = field_text(L, "from"), t.lift = field_num(L, "lift", 0);
    for (auto [field, list] : {std::pair{"to", &t.to}, {"drop", &t.drop}}) {
        if (lua_getfield(L, 1, field) == LUA_TTABLE)
            for (lua_Integer i = 1; lua_rawgeti(L, -1, i) == LUA_TSTRING; i++, lua_pop(L, 1)) list->push_back(lua_tostring(L, -1));
        lua_settop(L, 1);
    }
    if (t.from.empty() || t.to.empty()) luaL_error(L, "trade{} precisa de from e to");
    m.trades.push_back(t);
    return 0;
}

// fence_look { kind = "wall", piece = "base/SM_Base_Wall_2m", post = "base/SM_Base_Wall_Post", height = 2.85, length = 2 }
int l_fence_look(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "fence_look{} so pode aparecer ao carregar");
    luaL_checktype(L, 1, LUA_TTABLE);
    FenceLook k;
    const std::string kind = field_text(L, "kind");
    k.piece = field_text(L, "piece"), k.post = field_text(L, "post", ""), k.rail = field_text(L, "rail", "");
    k.height = field_num(L, "height", k.height), k.length = field_num(L, "length", k.length);
    if ((kind != "gate" && !fence_kind(kind)) || k.piece.empty() || k.height <= 0 || k.length <= 0)
        luaL_error(L, "fence_look{}: kind wall, wood, wire ou gate; piece e o modelo (kit/peca)");
    m.fence_looks[kind] = k;
    return 0;
}

// building { name = "Guarita", pieces = { { "block_floor", x, y, z, hx, hy, hz }, ... } }: boxes (y: their base, over the
// ground where it goes; h: half sides) the editor puts down together, as one building.
// of = "Gerador", level = 1: one level of a building; the editor swaps levels in place (renew @Building Other).
int l_building(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "building{} so pode aparecer ao carregar");
    luaL_checktype(L, 1, LUA_TTABLE);
    const std::string name = field_text(L, "name");
    if (name.empty() || lua_getfield(L, 1, "pieces") != LUA_TTABLE)
        luaL_error(L, "building{} precisa de name e pieces. Exemplo: building { name = \"Guarita\", pieces = { { \"block_floor\", 0, 0, 0, 1, 0.1, 1 } } }");
    std::vector<Placement> pieces;
    for (lua_Integer i = 1; lua_rawgeti(L, -1, i) == LUA_TTABLE; i++, lua_pop(L, 1)) {
        Placement p;
        double* const to[] = {&p.x, &p.y, &p.z, &p.box[0], &p.box[1], &p.box[2]};
        lua_rawgeti(L, -1, 1), p.archetype = luaL_checkstring(L, -1), lua_pop(L, 1);
        for (int k = 0; k < 6; k++) lua_rawgeti(L, -1, k + 2), *to[k] = luaL_checknumber(L, -1), lua_pop(L, 1);
        lua_rawgeti(L, -1, 8), p.yaw = luaL_optnumber(L, -1, 0), lua_pop(L, 1);  // the piece's own turn, degrees
        if (!ensure_archetype(m, p.archetype)) luaL_error(L, "building{}: archetype '%s' nao existe", p.archetype.c_str());
        pieces.push_back(p);
    }
    lua_pop(L, 1);
    m.buildings[name] = pieces;
    if (const std::string of = field_text(L, "of"); !of.empty()) m.building_levels[name] = {of, int(field_num(L, "level", 1))};
    return 0;
}

// adjust { "hero", "hold.support_at", 0, 0.03, 0.35 }
int l_adjust(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "adjust{} so pode aparecer ao carregar (placed.lua)");
    luaL_checktype(L, 1, LUA_TTABLE);
    Adjustment a;
    lua_rawgeti(L, 1, 1), lua_rawgeti(L, 1, 2);
    if (!lua_isstring(L, -2) || !lua_isstring(L, -1))
        luaL_error(L, "adjust{} comeca com o arquetipo e o campo. Exemplo: adjust { \"hero\", \"hold.support_at\", 0, 0.03, 0.35 }");
    a.archetype = lua_tostring(L, -2), a.field = lua_tostring(L, -1);
    lua_pop(L, 2);
    for (lua_Integer i = 3;; i++) {
        if (lua_rawgeti(L, 1, i) == LUA_TNIL) {
            lua_pop(L, 1);
            break;
        }
        a.values.push_back(luaL_checknumber(L, -1));
        lua_pop(L, 1);
    }
    auto it = m.archetypes.find(a.archetype);
    if (it == m.archetypes.end()) luaL_error(L, "adjust{}: archetype '%s' nao existe na fase", a.archetype.c_str());
    if (std::string e = adjust_archetype(it->second, a.field, a.values); !e.empty()) luaL_error(L, "adjust{}: %s", e.c_str());
    m.adjustments.push_back(a);
    return 0;
}

}  // namespace

// kit { name = "city", folder = "city", scale = 1, exact = false }
int l_kit(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "kit{} so pode aparecer ao carregar");
    luaL_checktype(L, 1, LUA_TTABLE);
    Kit k;
    k.name = field_text(L, "name"), k.folder = field_text(L, "folder", k.name), k.scale = field_num(L, "scale", 1);
    lua_getfield(L, 1, "exact");
    k.exact = lua_toboolean(L, -1);
    lua_pop(L, 1);
    if (k.name.empty() || k.name.find('/') != std::string::npos)
        luaL_error(L, "kit{} precisa de name (sem /). Exemplo: kit { name = \"city\", folder = \"city\" }");
    m.kits[k.name] = k;
    return 0;
}

void install_editing(lua_State* L) {
    lua_register(L, "kit", l_kit);
    lua_register(L, "place", l_place);
    lua_register(L, "adjust", l_adjust);
    lua_register(L, "building", l_building);
    lua_register(L, "trade", l_trade);
    lua_register(L, "fence_look", l_fence_look);
    lua_register(L, "fence", l_fence);
    lua_register(L, "cables", l_cables);
    lua_register(L, "walls", l_walls);
}
