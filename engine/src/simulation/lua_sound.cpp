// Vocabulario de som: sound{} na fase (receita); game.sound(nome) nos comportamentos. Nao muda a partida.
#include "lua_support.h"
#include <string>

namespace {

// sound { nome = "mar", tipo = "ruido", frequencia, duracao, volume, ataque, suave, repetir }
int l_sound_recipe(lua_State* L) {
    World& m = world(L);
    if (!m.loading) luaL_error(L, "sound{} so pode aparecer na fase (ao carregar); na partida, use game.sound(nome)");
    luaL_checktype(L, 1, LUA_TTABLE);
    SoundRecipe r;
    r.name = field_text(L, "name");
    if (r.name.empty()) luaL_error(L, "sound{} sem nome. Exemplo: sound { name = \"sino\", frequency = 440 }");
    r.kind = field_text(L, "kind", r.kind);
    if (r.kind != "tone" && r.kind != "noise") luaL_error(L, "som '%s': tipo e \"tone\" ou \"noise\"", r.name.c_str());
    r.frequency = field_num(L, "frequency", r.frequency);
    r.duration = field_num(L, "duration", r.duration);
    r.volume = field_num(L, "volume", r.volume);
    r.attack = field_num(L, "attack", r.attack);
    r.smooth = field_num(L, "smooth", r.smooth);
    lua_getfield(L, 1, "loop");
    r.loop = lua_toboolean(L, -1);
    lua_pop(L, 1);
    if (r.duration <= 0 || r.duration > 30) luaL_error(L, "som '%s': duracao de 0 a 30 segundos", r.name.c_str());
    if (r.volume < 0 || r.volume > 1) luaL_error(L, "som '%s': volume de 0 a 1", r.name.c_str());
    if (r.smooth < 0 || r.smooth >= 1) luaL_error(L, "som '%s': suave de 0 a 0.999", r.name.c_str());
    for (const SoundRecipe& o : m.sound_recipes)
        if (o.name == r.name) luaL_error(L, "ja existe um som chamado '%s'", r.name.c_str());
    m.sound_recipes.push_back(r);
    return 0;
}

// game.sound(nome): toca o sound (na janela; nos testes, so anota).
int l_play_sound(lua_State* L) {
    World& m = world(L);
    std::string name = luaL_checkstring(L, 1);
    bool exists = false;
    for (const SoundRecipe& r : m.sound_recipes) exists = exists || r.name == name;
    if (!exists) luaL_error(L, "game.sound: nao ha som chamado '%s' (defina com sound{} na fase)", name.c_str());
    m.pending_sounds.push_back(name);
    m.played_sounds.push_back({m.state.step, name});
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
