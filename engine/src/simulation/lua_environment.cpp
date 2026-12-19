// Level presentation vocabulary: environment{}, light{}, beacon{}, archetype{}, camera{}, controls{}. Never changes the match.
#include "lua_support.h"
#include <algorithm>
#include <cstring>
#include <tuple>

namespace {

// environment { sky = {r,g,b}, fog = {r,g,b}, fog_start = 8, fog_end = 30, ambient = 0.1, sun = 0,
//               exposure = 1, bloom = 0.35, bloom_threshold = 1, shadow_soft = 2, ao = 0.6, ao_size = 1, far_hills = 0, wet = 0, clouds = 0, saturation = 1, shafts = 0, grass = 0, smooth = 0, picture_scale = 1 }
//               (from exposure on: a number or a tunable's name, "BLOOM")
int l_environment(lua_State* L) {
    require_loading(L, "environment");
    Environment& a = world(L).environment;
    read_color_field(L, "sky", a.sky);
    std::memcpy(a.fog, a.sky, sizeof a.fog);
    read_color_field(L, "fog", a.fog);
    a.fog_start = field_num(L, "fog_start", a.fog_start);
    a.fog_end = field_num(L, "fog_end", a.fog_end);
    a.ambient_light = field_num(L, "ambient", a.ambient_light);
    a.sun = field_num(L, "sun", a.sun);
    for (auto [field, k] : {std::pair{"exposure", &a.exposure}, {"bloom", &a.bloom}, {"bloom_threshold", &a.bloom_threshold},
                            {"shadow_soft", &a.shadow_soft}, {"ao", &a.ao}, {"ao_size", &a.ao_size}, {"far_hills", &a.far_hills}, {"wet", &a.wet}, {"clouds", &a.clouds}, {"saturation", &a.saturation}, {"shafts", &a.shafts}, {"grass", &a.grass}, {"smooth", &a.smooth}, {"picture_scale", &a.picture_scale}})
        number_or_tunable(L, field, k->value, k->tunable);
    return 0;
}

// light { objeto = "faroleiro_1" ou x, y, z, cor = {...}, alcance = 5, intensidade = 1, combustivel = "oleo", reserva = 20 }
int l_light(lua_State* L) {
    require_loading(L, "light");
    World& m = world(L);
    if (m.lights.size() >= 8) luaL_error(L, "no maximo 8 luzes por fase");
    Light l;
    l.object = field_text(L, "object");
    l.pos = {field_num(L, "x", 0), field_num(L, "y", 0), field_num(L, "z", 0)};
    read_color(L, l.color);
    l.range = field_num(L, "range", l.range);
    l.intensity = field_num(L, "intensity", l.intensity);
    l.edge = field_num(L, "edge", l.edge);
    if (l.edge < 0 || l.edge > 1) luaL_error(L, "light{}: borda de 0 a 1");
    l.fuel = field_text(L, "fuel");
    l.low_fuel = field_num(L, "low_fuel", l.low_fuel);
    m.lights.push_back(l);
    return 0;
}

// beacon { objeto = "farol_lampada" ou x, y, z, cor, alcance, intensidade, abertura, giro, inclinacao, combustivel, reserva }
int l_beacon(lua_State* L) {
    require_loading(L, "beacon");
    Beacon& f = world(L).beacon;
    if (f.exists) luaL_error(L, "so um farol por fase");
    f.exists = true;
    f.object = field_text(L, "object"), f.archetype = field_text(L, "archetype"), f.bulb = field_num(L, "bulb", 0), f.air = field_num(L, "air", 0);
    f.head = field_text(L, "head"), f.alarm = field_text(L, "alarm"), read_color_field(L, "alarm_color", f.alarm_color);
    f.pos = {field_num(L, "x", 0), field_num(L, "y", 0), field_num(L, "z", 0)};
    read_color(L, f.color);
    f.range = field_num(L, "range", f.range);
    f.intensity = field_num(L, "intensity", f.intensity);
    f.aperture = field_num(L, "aperture", f.aperture);
    f.yaw = field_num(L, "spin", f.yaw);
    f.tilt = field_num(L, "tilt", f.tilt);
    f.fuel = field_text(L, "fuel");
    f.low_fuel = field_num(L, "low_fuel", f.low_fuel);
    f.lamp.range = f.range, f.lamp.intensity = f.intensity, f.lamp.angle = f.aperture * 180 / 3.14159265358979, f.lamp.bulb = 0;
    f.lamp.skip = 0.6;  // its own lantern throws no shadow
    return 0;
}

// Number in the table on top of the stack (or the fallback).
double number_in(lua_State* L, const char* name, double fallback) {
    lua_getfield(L, -1, name);
    const double v = lua_isnil(L, -1) ? fallback : luaL_checknumber(L, -1);
    lua_pop(L, 1);
    return v;
}

std::string text_in(lua_State* L, const char* name, const std::string& fallback) {
    lua_getfield(L, -1, name);
    std::string v = lua_isstring(L, -1) ? lua_tostring(L, -1) : fallback;
    lua_pop(L, 1);
    return v;
}

// animations = { idle = "idle.fbx", walk = ..., run = ..., jump = ..., armed = { file = "raise.fbx", loop = false } }
// { file = ..., from = 0.45 }: starts that far into the clip. arms = "walk": the arms are those of that animation
// (arms_phase = 0.5: it starts on the other foot; arms_still = true: held there; arms_from = "Spine": the whole torso with them).
// poses = { down = "die.fbx" }: any name, played once and held while the value "pose" says it (field "poses").
void read_animations(lua_State* L, Archetype& a, const char* field) {
    const bool poses = std::string(field) == "poses";
    if (lua_getfield(L, 1, field) == LUA_TTABLE) {
        lua_pushnil(L);
        while (lua_next(L, -2)) {
            const std::string state = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : "";
            std::string base = state.rfind("armed_", 0) == 0 ? state.substr(6) : state;
            base = base.substr(0, std::min(base.find("_forward_"), std::min(base.find("_backward"), std::min(base.find("_left"), base.find("_right")))));  // walk_left: sideways
            static const char* known[] = {"idle", "walk", "jog", "run", "sprint", "jump", "jump_up", "jump_loop", "jump_land"};
            auto is_known = [&](const std::string& b) { return std::find(std::begin(known), std::end(known), b) != std::end(known); };
            const size_t cut = base.find('_');  // a stance in front: crouch_walk (value stance = "crouch")
            if (!is_known(base) && cut != std::string::npos && is_known(base.substr(cut + 1))) base = base.substr(cut + 1);
            if (state != "armed" && !poses && !is_known(base))
                luaL_error(L, "archetype{}: animations aceita idle, walk, jog, run, sprint, jump, jump_up, jump_loop, jump_land "
                              "(e as mesmas com armed_ ou uma postura como crouch_ na frente) e armed; outras vao em poses "
                              "(veio '%s')", state.c_str());
            ClipFile clip;
            clip.loop = !poses && base != "jump" && base != "jump_up" && base != "jump_land";
            if (lua_istable(L, -1)) {
                clip.file = text_in(L, "file", ""), clip.arms = text_in(L, "arms", ""), clip.arms_from = text_in(L, "arms_from", clip.arms_from.c_str());
                lua_getfield(L, -1, "arms_phase");
                lua_getfield(L, -2, "arms_still");
                clip.arms_phase = lua_tonumber(L, -2), clip.arms_still = lua_toboolean(L, -1);
                lua_pop(L, 2);
                lua_getfield(L, -1, "loop");
                if (!lua_isnil(L, -1)) clip.loop = lua_toboolean(L, -1);
                lua_pop(L, 1);
                lua_getfield(L, -1, "from");
                clip.from = lua_isnumber(L, -1) ? lua_tonumber(L, -1) : 0;
                lua_pop(L, 1);
                if (clip.from < 0) luaL_error(L, "archetype{}: animations.%s: from e em segundos, 0 ou mais", state.c_str());
                if (clip.file.empty()) luaL_error(L, "archetype{}: animations.%s precisa de file", state.c_str());
            } else {
                clip.file = luaL_checkstring(L, -1);
            }
            a.animations[state] = clip;
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);
}

// hold = { visual = "rifle.fbx", texture = "palette.png", bone = "mixamorig:RightHand", support = "LeftHand",
//          support_at = { x, y, z } (where the support hand holds the item), support_turn = { x, y, z } (degrees),
//          x, y, z, turn_x, turn_y, turn_z, scale }
void read_hold(lua_State* L, Archetype& a) {
    if (lua_getfield(L, 1, "hold") == LUA_TTABLE) {
        HeldItem& h = a.hold;
        h.visual = text_in(L, "visual", "");
        h.texture = text_in(L, "texture", "");
        h.bone = text_in(L, "bone", h.bone);
        h.support = text_in(L, "support", "");
        if (lua_getfield(L, -1, "support_at") == LUA_TTABLE) {  // { x, y, z } in the item
            for (int i = 0; i < 3; i++) {
                lua_rawgeti(L, -1, i + 1);
                h.support_at[i] = luaL_checknumber(L, -1);
                lua_pop(L, 1);
            }
            h.has_support_at = true;
        }
        lua_pop(L, 1);
        if (lua_getfield(L, -1, "support_turn") == LUA_TTABLE) {  // { x, y, z } degrees
            for (int i = 0; i < 3; i++) {
                lua_rawgeti(L, -1, i + 1);
                h.support_turn[i] = luaL_checknumber(L, -1);
                lua_pop(L, 1);
            }
        }
        lua_pop(L, 1);
        h.scale = number_in(L, "scale", 1);
        const char* offset[3] = {"x", "y", "z"};
        const char* turn[3] = {"turn_x", "turn_y", "turn_z"};
        for (int i = 0; i < 3; i++) h.offset[i] = number_in(L, offset[i], 0), h.turn[i] = number_in(L, turn[i], 0);
        if (h.visual.empty()) luaL_error(L, "archetype{}: hold precisa de visual. Exemplo: hold = { visual = \"rifle.fbx\" }");
    }
    lua_pop(L, 1);
}

// wear = { { piece = "backpack", bone = "Spine2", hides = false }, ... }: models of other archetypes worn on the body (WornItem)
void read_wear(lua_State* L, Archetype& a) {
    if (lua_getfield(L, 1, "wear") == LUA_TTABLE)
        for (lua_Integer i = 1, n = luaL_len(L, -1); i <= n; i++, lua_pop(L, 1)) {
            WornItem item;
            if (lua_rawgeti(L, -1, i) == LUA_TTABLE) item.piece = text_in(L, "piece", ""), item.bone = text_in(L, "bone", ""), lua_getfield(L, -1, "hides"), item.hides = lua_toboolean(L, -1), lua_pop(L, 1);
            if (item.piece.empty() || item.bone.empty()) luaL_error(L, "archetype{}: cada item de wear precisa de piece e bone. Exemplo: wear = { { piece = \"backpack\", bone = \"Spine2\" } }");
            a.wear.push_back(item);
        }
    lua_pop(L, 1);
}

// archetype { name = "tree", visual = "tree.glb", scale = 1 }: final model for a kind of thing (blockout
// when the file is not in the assets folder). Terrain props use the archetypes "tree" and "rock".
// Animated character: visual = "player.fbx", texture = "player.jpg", animations = { idle, walk, run, jump },
// walk_speed, run_speed (m/s of the clips), hold = { visual, texture, bone, x, y, z, turn_x, turn_y, turn_z }.
int l_archetype(lua_State* L) {
    require_loading(L, "archetype");
    Archetype a;
    a.name = field_text(L, "name");
    a.visual = field_text(L, "visual");
    a.scale = field_num(L, "scale", 1);
    a.texture = field_text(L, "texture");
    lua_getfield(L, 1, "stairs"), a.stairs = lua_toboolean(L, -1), lua_pop(L, 1);
    a.stairs_under = field_num(L, "under", 0);
    lua_getfield(L, 1, "rail"), a.rail = lua_toboolean(L, -1), lua_pop(L, 1);
    lua_getfield(L, 1, "bush"), a.bush = lua_toboolean(L, -1), lua_pop(L, 1);
    a.tile[0] = field_num(L, "tile", 2), a.tile[1] = field_num(L, "tile_up", a.tile[0]);
    if (a.tile[0] <= 0 || a.tile[1] <= 0) luaL_error(L, "archetype{}: tile e tile_up sao metros, maiores que 0");
    read_color(L, a.color);
    read_color_field(L, "lit", a.lit), a.lit_glow = field_num(L, "lit_glow", 0), a.glass = int(field_num(L, "glass", 0));
    a.walk_speed = field_num(L, "walk_speed", a.walk_speed);
    a.run_speed = field_num(L, "run_speed", a.run_speed);
    a.armed_from = field_text(L, "armed_from", a.armed_from);
    read_animations(L, a, "animations");
    read_animations(L, a, "poses");
    read_hold(L, a), read_wear(L, a);
    if (a.name.empty()) luaL_error(L, "archetype{} precisa de name. Exemplo: archetype { name = \"tree\", visual = \"tree.glb\" }");
    world(L).archetypes[a.name] = a;
    return 0;
}

// controls { walk = 0.45 }: the movement keys alone send "move" this long (walking); Shift held, the full 1 (running).
// aim = true: the right button (LT) held aims, the left one (RT) shoots (game.aim); R (X) sends "reload".
// Without controls{}, the keys always send 1. The stick is not touched (pushed a little = walking).
int l_controls(lua_State* L) {
    require_loading(L, "controls");
    luaL_checktype(L, 1, LUA_TTABLE);
    const double w = field_num(L, "walk", 1);
    if (w <= 0 || w > 1) luaL_error(L, "controls{}: walk vai de 0 (fora) a 1");
    world(L).key_walk = w;
    lua_getfield(L, 1, "aim");
    world(L).aim_controls = lua_toboolean(L, -1);
    lua_pop(L, 1);
    // mouse = { turn, tilt, aim }, pad = { turn, tilt, aim, dead, dead_camera, curve }: numbers or names of tunables
    Steering& s = world(L).steering;
    const std::tuple<const char*, const char*, double*> fields[] = {
        {"mouse", "turn", &s.mouse_turn}, {"mouse", "tilt", &s.mouse_tilt}, {"mouse", "aim", &s.mouse_aim},
        {"pad", "turn", &s.pad_turn}, {"pad", "tilt", &s.pad_tilt}, {"pad", "aim", &s.pad_aim},
        {"pad", "dead", &s.pad_dead}, {"pad", "dead_camera", &s.pad_dead_camera}, {"pad", "curve", &s.pad_curve}};
    for (auto [device, name, value] : fields) {
        if (lua_getfield(L, 1, device) == LUA_TTABLE) {
            if (lua_getfield(L, -1, name) == LUA_TSTRING) s.tuned[std::string(device) + "_" + name] = lua_tostring(L, -1);
            else if (!lua_isnil(L, -1)) *value = luaL_checknumber(L, -1);
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
    }
    return 0;
}

// camera { follow = "player", distance = 4.5, height = 0.7, shoulder = 0.6, top = 0.5, tilt_up = 72, tilt_down = 20 }
// Each number may instead name a tunable{} (distance = "CAMERA_DISTANCE"): the owner changes it in the panel.
int l_camera(lua_State* L) {
    require_loading(L, "camera");
    FollowCamera& c = world(L).camera;
    c.follow = field_text(L, "follow");
    const std::pair<const char*, double*> fields[] = {{"distance", &c.distance}, {"height", &c.height}, {"shoulder", &c.shoulder},
                                                     {"top", &c.top}, {"tilt_up", &c.tilt_up}, {"tilt_down", &c.tilt_down},
                                                     {"aim_distance", &c.aim_distance}, {"aim_turn", &c.aim_turn}};
    for (auto [name, value] : fields) {
        lua_getfield(L, 1, name);
        if (lua_type(L, -1) == LUA_TSTRING) c.tuned[name] = lua_tostring(L, -1);
        else if (!lua_isnil(L, -1)) *value = luaL_checknumber(L, -1);
        lua_pop(L, 1);
    }
    if (c.follow.empty()) luaL_error(L, "camera{} precisa de follow. Exemplo: camera { follow = \"player\" }");
    return 0;
}

// attachment { object = "keeper_1", shape = "sphere" | "box", size = 0.1, x, y, z (offset), color, glow = 1 }
int l_attachment(lua_State* L) {
    require_loading(L, "attachment");
    Attachment e;
    e.object = field_text(L, "object");
    if (e.object.empty()) luaL_error(L, "attachment{} precisa de objeto. Exemplo: attachment { object = \"heroi\", y = 0.5 }");
    std::string shape = field_text(L, "shape", "box");
    if (shape != "box" && shape != "sphere") luaL_error(L, "attachment{}: forma e \"box\" ou \"sphere\"");
    e.shape = shape == "sphere" ? ShapeKind::sphere : ShapeKind::box;
    e.size = field_num(L, "size", e.size);
    e.offset = {field_num(L, "x", 0), field_num(L, "y", 0), field_num(L, "z", 0)};
    read_color(L, e.color);
    e.glow = field_num(L, "glow", 0);
    world(L).attachments.push_back(e);
    return 0;
}

}  // namespace

void install_environment(lua_State* L) {
    lua_register(L, "environment", l_environment);
    lua_register(L, "light", l_light);
    lua_register(L, "beacon", l_beacon);
    lua_register(L, "attachment", l_attachment);
    lua_register(L, "camera", l_camera);
    lua_register(L, "controls", l_controls);
    lua_register(L, "archetype", l_archetype);
}
