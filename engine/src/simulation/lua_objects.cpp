// Vocabulario de objetos: box{}, sphere{}, ground{}, seed() na fase; game.create/destruir/achar/passo.
#include <algorithm>
#include "power_grid.h"
#include "lua_support.h"
#include <string>

void read_values(lua_State* L, Object& o);  // lua_values.cpp

namespace {

// --- vocabulario da fase ---
// Le a tabela no indice 1: { nome, x, y, z, tamanho|raio, cor, comportamento, parado }.
Object read_object(lua_State* L, ShapeKind f, const char* example, bool name_required) {
    luaL_checktype(L, 1, LUA_TTABLE);
    Object o;
    lua_getfield(L, 1, "name");
    if (lua_isstring(L, -1)) o.name = lua_tostring(L, -1);
    else if (name_required) luaL_error(L, "objeto sem nome. Exemplo: %s", example);
    lua_getfield(L, 1, "behavior");
    if (lua_isstring(L, -1)) o.behavior = lua_tostring(L, -1);
    lua_getfield(L, 1, "fixed");
    o.movable = !lua_toboolean(L, -1);
    lua_getfield(L, 1, "archetype");
    if (lua_isstring(L, -1)) o.archetype = lua_tostring(L, -1);
    lua_pop(L, 4);
    o.shape = f;
    if (f == ShapeKind::sphere) o.color[0] = 0.85f, o.color[1] = 0.85f, o.color[2] = 0.9f;
    else if (f == ShapeKind::capsule) o.color[0] = 0.85f, o.color[1] = 0.75f, o.color[2] = 0.45f;
    else o.color[0] = 0.8f, o.color[1] = 0.55f, o.color[2] = 0.3f;
    read_color(L, o.color);
    o.half_height = field_num(L, f == ShapeKind::sphere ? "radius" : "size", 0.5);
    if (o.half_height <= 0) luaL_error(L, "'%s' precisa ser maior que zero", f == ShapeKind::sphere ? "radius" : "size");
    o.origin = {field_num(L, "x", 0), field_num(L, "y", 0), field_num(L, "z", 0)};
    read_values(L, o);
    return o;
}

// A C++ error becomes a Lua error (with file and line) instead of crossing Lua.
void add_or_error(lua_State* L, World& m, const Object& o) {
    std::string error;
    try {
        add_object(m, o);
    } catch (const std::exception& e) {
        error = e.what();
    }
    if (!error.empty()) luaL_error(L, "%s", error.c_str());
}

int create_object(lua_State* L, ShapeKind f, const char* example) {
    World& m = world(L);
    if (!m.loading)
        luaL_error(L, "durante a partida, crie com game.create(\"%s\", { ... })", f == ShapeKind::sphere ? "sphere" : "box");
    add_or_error(L, m, read_object(L, f, example, true));
    return 0;
}

int l_box(lua_State* L) { return create_object(L, ShapeKind::box, "box { name = \"c1\", y = 5, size = 0.5 }"); }
int l_sphere(lua_State* L) { return create_object(L, ShapeKind::sphere, "sphere { name = \"bola\", y = 5, radius = 0.5 }"); }

// character { name = "player", x, y, z, height = 1.8, radius = 0.3, behavior, color }: upright capsule that
// never tips over; its behavior moves it by setting the velocity (game.impulse).
int l_character(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "character{} so pode aparecer na fase");
    Object o = read_object(L, ShapeKind::capsule, "character { name = \"player\", y = 2 }", true);
    const double height = field_num(L, "height", 1.8);
    o.radius = field_num(L, "radius", 0.3);
    if (height <= 2 * o.radius || o.radius <= 0) luaL_error(L, "character{}: height precisa ser maior que 2 x radius");
    o.half_height = height / 2;
    add_or_error(L, m, o);
    return 0;
}

int l_ground(lua_State* L) {
    Object o;
    o.name = "ground";
    o.half_height = 50, o.origin = {0, -50, 0}, o.movable = false;  // topo em y = 0
    o.color[0] = 0.45f, o.color[1] = 0.6f, o.color[2] = 0.4f;
    if (lua_istable(L, 1)) read_color(L, o.color);
    add_or_error(L, world(L), o);
    return 0;
}

// game.create("box" | "sphere", { ... }) -> name. During a match, born at the end of the step.
int l_create(lua_State* L) {
    std::string kind = luaL_checkstring(L, 1);
    if (kind != "box" && kind != "sphere") luaL_error(L, "game.create aceita \"box\" ou \"sphere\", veio \"%s\"", kind.c_str());
    luaL_checktype(L, 2, LUA_TTABLE);
    lua_remove(L, 1);
    ShapeKind f = kind == "sphere" ? ShapeKind::sphere : ShapeKind::box;
    Object o = read_object(L, f, "game.create(\"box\", { x = 1, y = 5 })", false);
    World& m = world(L);
    m.state.created++;
    if (o.name.empty()) o.name = kind + "_" + std::to_string(m.state.created);
    if (m.loading) {
        add_or_error(L, m, o);
    } else {
        bool duplicate = find_object(m, o.name) != nullptr;
        for (const Object& p : m.to_create) duplicate = duplicate || p.name == o.name;
        if (duplicate) luaL_error(L, "ja existe um objeto chamado '%s'", o.name.c_str());
        m.to_create.push_back(o);
    }
    lua_pushstring(L, o.name.c_str());
    return 1;
}

// game.destroy(self): the object is removed at the end of the step.
int l_destroy(lua_State* L) {
    World& m = world(L);
    const std::string name = object_arg(L, 1).name;
    for (const std::string& n : m.to_destroy)
        if (n == name) return 0;
    m.to_destroy.push_back(name);
    return 0;
}

// game.step() -> numero do passo atual da partida.
int l_step(lua_State* L) {
    lua_pushinteger(L, lua_Integer(world(L).state.step));
    return 1;
}

// game.find(nome) -> numero do objeto, ou nil.
int l_find(lua_State* L) {
    World& m = world(L);
    const char* name = luaL_checkstring(L, 1);
    for (size_t i = 0; i < m.state.objects.size(); i++)
        if (m.state.objects[i].name == name) {
            lua_pushinteger(L, lua_Integer(i + 1));
            return 1;
        }
    lua_pushnil(L);
    return 1;
}

// game.first("city/SM_Item_Keycard") -> the first object of that archetype, or nil.
int l_first(lua_State* L) {
    const World& m = world(L);
    const char* archetype = luaL_checkstring(L, 1);
    for (size_t i = 0; i < m.state.objects.size(); i++)
        if (m.state.objects[i].archetype == archetype) return lua_pushinteger(L, lua_Integer(i + 1)), 1;
    return lua_pushnil(L), 1;
}

// game.all("block_button"): every object of that archetype, in the fixed order.
int l_all(lua_State* L) {
    const World& m = world(L);
    const char* archetype = luaL_checkstring(L, 1);
    lua_newtable(L);
    lua_Integer n = 0;
    for (size_t i = 0; i < m.state.objects.size(); i++)
        if (m.state.objects[i].archetype == archetype) lua_pushinteger(L, lua_Integer(i + 1)), lua_rawseti(L, -2, ++n);
    return 1;
}

// game.group(o) -> the building the placed piece is part of ("Dormitório"), or nil.
int l_group(lua_State* L) {
    const World& m = world(L);
    const Object& o = object_arg(L, 1);
    for (const Placement& p : m.placed)
        if (p.name == o.name) return p.group.empty() ? (lua_pushnil(L), 1) : (lua_pushstring(L, p.group.c_str()), 1);
    return lua_pushnil(L), 1;
}

// game.linked("Gerador") -> the other buildings on its power network (cables{}, power_grid.h), in map order. Of a piece
// standing in a line (cables{ poles }, by its name: a lamp post): the buildings of its network ({}: on none).
int l_linked(lua_State* L) {
    const World& m = world(L);
    const std::string me = luaL_checkstring(L, 1);
    lua_newtable(L);
    lua_Integer n = 0;
    const PowerGrid grid = power_grid(m.placed, m.fences, m.cables);
    for (size_t i = 0; i < grid.nets.size(); i++) {
        const auto& net = grid.nets[i];
        if (std::find(net.begin(), net.end(), me) != net.end() || std::find(grid.poles[i].begin(), grid.poles[i].end(), me) != grid.poles[i].end())
            for (const std::string& g : net)
                if (g != me) lua_pushstring(L, g.c_str()), lua_rawseti(L, -2, ++n);
    }
    return 1;
}

int l_seed(lua_State* L) {
    world(L).state.rng.s = (uint64_t)luaL_checkinteger(L, 1);
    return 0;
}

}  // namespace

// Registers the vocabulary (before the tables are locked).
void install_objects(lua_State* L) {
    lua_register(L, "box", l_box);
    lua_register(L, "sphere", l_sphere);
    lua_register(L, "ground", l_ground);
    lua_register(L, "character", l_character);
    lua_register(L, "seed", l_seed);
    lua_getglobal(L, "game");
    const luaL_Reg api[] = {{"create", l_create}, {"destroy", l_destroy}, {"find", l_find}, {"first", l_first}, {"all", l_all}, {"group", l_group}, {"linked", l_linked}, {"step", l_step}};
    for (const luaL_Reg& r : api) lua_pushcfunction(L, r.func), lua_setfield(L, -2, r.name);
    lua_pop(L, 1);
}
