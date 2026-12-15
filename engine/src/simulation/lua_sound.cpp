// Vocabulario de som: sound{} na fase (receita); game.sound(nome) nos comportamentos. Nao muda a partida.
#include "lua_support.h"
#include <string>

namespace {

// The table on the top of the stack, as one sound or as a part of one (then without a name).
SoundRecipe read_recipe(lua_State* L, const std::string& of) {
    SoundRecipe r;
    r.name = field_text(L, "name");
    const std::string who = of.empty() ? r.name : of;
    if (who.empty()) luaL_error(L, "sound{} sem nome. Exemplo: sound { name = \"sino\", frequency = 440 }");
    r.kind = field_text(L, "kind", r.kind);
    if (r.kind != "tone" && r.kind != "noise") luaL_error(L, "som '%s': tipo e \"tone\" ou \"noise\"", who.c_str());
    lua_getfield(L, 1, "parts");
    const bool whole = of.empty() && lua_istable(L, -1);
    lua_pop(L, 1);
    r.frequency = field_num(L, "frequency", r.frequency);
    r.duration = field_num(L, "duration", r.duration);
    r.volume = field_num(L, "volume", whole ? 1 : r.volume);
    r.attack = field_num(L, "attack", r.attack);
    r.smooth = field_num(L, "smooth", r.smooth);
    r.slide = field_num(L, "slide", r.slide);
    r.reach = field_num(L, "reach", r.reach);
    r.at = field_num(L, "at", r.at);
    r.file = field_text(L, "file");
    r.vary = field_num(L, "vary", r.vary);
    if (r.vary < 0 || r.vary > 0.5) luaL_error(L, "som '%s': vary de 0 a 0.5", who.c_str());
    lua_getfield(L, 1, "loop");
    r.loop = lua_toboolean(L, -1);
    lua_pop(L, 1);
    if (r.duration <= 0 || r.duration > 30 || r.at < 0 || r.at > 30) luaL_error(L, "som '%s': duracao de 0 a 30 segundos", who.c_str());
    if (r.volume < 0 || r.volume > 1) luaL_error(L, "som '%s': volume de 0 a 1", who.c_str());
    if (r.smooth < 0 || r.smooth >= 1) luaL_error(L, "som '%s': suave de 0 a 0.999", who.c_str());
    if (r.reach <= 0) luaL_error(L, "som '%s': reach em metros, maior que 0", who.c_str());
    return r;
}

// sound { name = "mar", kind = "noise", frequency, duration, volume, attack, smooth, slide, reach, loop }, or
// recorded: sound { name = "step", file = "sounds/steps_concrete" (a file or a folder: they take turns), vary = 0.05,
// volume, reach, loop, parts = { ... made-up ones, used while the files are missing } }; a part may be a file too; or made of
// parts: sound { name = "shot", volume = 0.5, reach = 40, parts = { { kind = "noise", ... }, { at = 0.02, ... } } }
int l_sound_recipe(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "sound{} so pode aparecer na fase (ao carregar); na partida, use game.sound(nome)");
    luaL_checktype(L, 1, LUA_TTABLE);
    SoundRecipe r = read_recipe(L, "");
    lua_getfield(L, 1, "parts");
    if (lua_istable(L, -1)) {
        const int parts = lua_gettop(L), count = int(lua_rawlen(L, parts));
        for (int i = 1; i <= count; i++) {
            lua_pushvalue(L, 1);          // field_text and field_num read the table at 1
            lua_rawgeti(L, parts, i);
            luaL_checktype(L, -1, LUA_TTABLE);
            lua_replace(L, 1);
            r.parts.push_back(read_recipe(L, r.name));
            lua_replace(L, 1);
        }
    }
    lua_settop(L, 1);
    for (const SoundRecipe& o : m.sound_recipes)
        if (o.name == r.name) luaL_error(L, "ja existe um som chamado '%s'", r.name.c_str());
    m.sound_recipes.push_back(r);
    return 0;
}

// game.sound(name [, object | x, y, z]): plays it (in the window; tests only note it). With a place: from there
// (side, distance). Never changes the match.
int l_play_sound(lua_State* L) {
    World& m = world(L);
    PendingSound s;
    s.name = luaL_checkstring(L, 1);
    bool exists = false;
    for (const SoundRecipe& r : m.sound_recipes) exists = exists || r.name == s.name;
    if (!exists) luaL_error(L, "game.sound: nao ha som chamado '%s' (defina com sound{} na fase)", s.name.c_str());
    s.placed = !lua_isnoneornil(L, 2);
    if (!lua_isnoneornil(L, 3)) s.at = {luaL_checknumber(L, 2), luaL_checknumber(L, 3), luaL_checknumber(L, 4)};
    else if (s.placed) s.at = m.physics.position(object_arg(L, 2).body);
    if (m.pending_sounds.size() < 64) m.pending_sounds.push_back(s);
    m.played_sounds.push_back({m.state.step, s.name});
    if (m.played_sounds.size() > 50) m.played_sounds.erase(m.played_sounds.begin());
    return 0;
}

}  // namespace

void install_sound(lua_State* L) {
    lua_register(L, "sound", l_sound_recipe);
    lua_getglobal(L, "game");
    lua_pushcfunction(L, l_play_sound), lua_setfield(L, -2, "sound");
    lua_pop(L, 1);
}
