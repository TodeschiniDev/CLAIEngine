// The Colocar tool: the chosen piece follows the mouse (drawn by ghost.cpp) and each click puts one there, on
// the ground or on top of another piece. Also where a dragged piece lands, and the exact pick.
#include "editor.h"
#include "still_hit.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

std::string fixed(float v) {
    char b[24];
    std::snprintf(b, sizeof b, "%.2f", v);
    return b;
}

constexpr double FAR_AWAY = 600;  // meters the mouse ray goes
constexpr float HOLD_TURN = 0.6f;  // m the mouse goes from the spot, button held, before the piece turns

}  // namespace

Hit still_hit(const World& w, Vector3 a, Vector3 b, const std::string& ignore, bool airy) { return still_hit(w, a, b, std::vector<std::string>{ignore}, airy); }

Hit still_hit(const World& w, Vector3 a, Vector3 b, const std::vector<std::string>& ignore, bool airy) {
    std::vector<uint32_t> skip;
    for (const Object& o : w.state.objects)
        if (o.movable || std::find(ignore.begin(), ignore.end(), o.name) != ignore.end()) skip.push_back(o.body);
    Hit h;
    uint32_t body = PhysicsWorld::NO_BODY;
    const double f = w.physics.raycast(a, b, &body, PhysicsWorld::NO_BODY, skip, airy);
    if (f < 0) return h;
    h.any = true, h.at = {a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.z + (b.z - a.z) * f};
    for (const Object& o : w.state.objects)
        if (o.body == body) h.object = &o;
    return h;
}

bool Editor::placing() const { return click_places && !place_archetype.empty() && !player_pick; }

// Where a piece goes with the mouse there: on top of the piece under the mouse, or on the ground (against a wall's
// side: at its foot). The grid holds on the ground; over a piece only what is built on the grid (pivot on a corner)
// keeps to it, the rest (a crate on a table) goes exactly where the mouse is.
bool Editor::land(const World& w, const float from[3], const float dir[3], const std::string& archetype, const std::string& ignore, float out[3]) const {
    float ground[3];
    const bool has_ground = ground_hit(w, from, dir, ground);
    const Vector3 eye{from[0], from[1], from[2]};
    const Hit h = still_hit(w, eye, {eye.x + dir[0] * FAR_AWAY, eye.y + dir[1] * FAR_AWAY, eye.z + dir[2] * FAR_AWAY}, ignore);
    auto away = [&](double x, double y, double z) { return std::hypot(x - eye.x, y - eye.y, z - eye.z); };
    const bool on_thing = h.object && (!has_ground || away(h.at.x, h.at.y, h.at.z) < away(ground[0], ground[1], ground[2]));
    if (!on_thing && !has_ground) return false;
    Vector3 p{ground[0], ground[1] + 0.5, ground[2]};  // over the spot: what is below it holds the piece
    if (on_thing) p = {h.at.x - dir[0] * 0.02, h.at.y - dir[1] * 0.02, h.at.z - dir[2] * 0.02};
    const double soil = w.terrain.enabled ? terrain_height(w.terrain, p.x, p.z) : 0;
    const Hit under = still_hit(w, p, {p.x, std::min(p.y, soil) - 1, p.z}, ignore);
    out[0] = float(p.x), out[1] = float(soil), out[2] = float(p.z);
    if (on_thing && under.object && under.at.y > soil) {
        const float top = float(under.at.y);
        if (!centered || !centered(archetype)) snap(out);
        out[1] = top;
        return true;
    }
    const float walk = under.any && !under.object ? float(under.at.y) : out[1];  // a sidewalk over the soil
    snap(out);
    if (!w.terrain.enabled) return true;
    if (walk > soil + 0.05) return out[1] = walk, true;
    const double here = terrain_height(w.terrain, out[0], out[2]);  // flat around: exactly on it (no step of 25 cm)
    bool flat = true;
    for (const auto& [dx, dz] : {std::pair{1.0, 0.0}, {-1.0, 0.0}, {0.0, 1.0}, {0.0, -1.0}})
        flat = flat && std::fabs(terrain_height(w.terrain, out[0] + dx, out[2] + dz) - here) < 0.02;
    if (flat) out[1] = float(here);
    return true;
}

void Editor::place_input(const World& w, const Controls& c, const float from[3], const float dir[3], std::vector<std::string>& out) {
    ghost = false;
    if (!placing()) return;
    if (c.toggle_pause) return holding = false, place_archetype.clear();  // Esc: nothing in the hand (nor put)
    if (!c.mouse_right && (c.rotate_left || c.rotate_right)) {
        const float step = grid ? 90.0f : 15.0f;
        place_yaw = std::fmod(std::round((place_yaw + (c.rotate_left ? step : -step)) / step) * step + 360, 360.0f);
    }
    if (c.raise || c.lower) place_lift += (grid ? floor_step : 0.25f) * (c.raise ? 1.0f : -1.0f);
    if (holding) {  // pressed: the piece stays there and turns toward the mouse; let go: it is put down
        ghost = true;
        for (int i = 0; i < 3; i++) ghost_at[i] = hold_at[i];
        if (dir[1] < -1e-4f) {
            const float s = (hold_at[1] - from[1]) / dir[1], dx = from[0] + dir[0] * s - hold_at[0], dz = from[2] + dir[2] * s - hold_at[2];
            if (s > 0 && std::hypot(dx, dz) > HOLD_TURN) {  // yaw: local x -> (cos, 0, -sin)
                const float step = grid ? 15.0f : 5.0f, a = std::atan2(-dz, dx) * 180 / 3.14159265f;
                place_yaw = std::fmod(std::round(a / step) * step + 360, 360.0f);
            }
        }
        if (!c.mouse_left) out.push_back(place_command(hold_at[0], hold_at[1], hold_at[2])), holding = false;
        return;
    }
    if (c.mouse_away) return;
    ghost = land(w, from, dir, place_archetype, "", ghost_at);
    if (ghost && !loose) {
        double half[3] = {0.5, 0.5, 0.5};
        if (float m[3]; measure && measure(place_archetype, m)) half[0] = m[0], half[1] = m[1], half[2] = m[2];
        stick(w, place_archetype, place_yaw, half, "", ghost_at);
    }
    ghost_at[1] += place_lift;
    if (ghost && c.mouse_left_down) {
        holding = true;
        for (int i = 0; i < 3; i++) hold_at[i] = ghost_at[i];
    }
}

std::string Editor::place_command(float x, float y, float z) const {
    std::string c = "place " + place_archetype + " " + fixed(x) + " " + fixed(y) + " " + fixed(z) + " " + fixed(place_yaw);
    float half[3];
    if (measure && measure(place_archetype, half))
        for (float h : half) c += " " + fixed(std::max(h, 0.05f));
    return c;
}

// The placed piece under the mouse: the one its shape says; small ones (a card) also from a little beside.
std::string Editor::pick(const World& w, const float from[3], const float dir[3]) const {
    const Vector3 eye{from[0], from[1], from[2]};
    const Hit h = still_hit(w, eye, {eye.x + dir[0] * FAR_AWAY, eye.y + dir[1] * FAR_AWAY, eye.z + dir[2] * FAR_AWAY}, "", true);
    std::string best = h.object && edits.find(h.object->name) ? h.object->name : "";
    const float reach = h.any ? float(std::hypot(h.at.x - eye.x, h.at.y - eye.y, h.at.z - eye.z)) + 0.3f : 1e9f;
    float nearest = 1e9f;
    for (const Placement& p : edits.placed()) {
        const Object* o = nullptr;
        for (const Object& x : w.state.objects)
            if (x.name == p.name) o = &x;
        if (!o || o->half_height > 0.15 || float(std::max(p.box[0], p.box[2])) > 0.6f) continue;
        const Vector3 c = w.physics.position(o->body);
        const double to[3] = {c.x - eye.x, c.y - eye.y, c.z - eye.z}, along = to[0] * dir[0] + to[1] * dir[1] + to[2] * dir[2];
        const double away2 = to[0] * to[0] + to[1] * to[1] + to[2] * to[2] - along * along;
        if (along > 0 && along < reach && away2 < 0.15 * 0.15 && along < nearest) nearest = float(along), best = p.name;
    }
    return best;
}

// Opening the editor: the same place seen from farther and from above (the game's camera is right at the player's back).
void Editor::open_view(View& view) const {
    if (view.distance >= 10) return;  // already far (a game seen from above)
    view.distance = 18;
    view.tilt = std::max(view.tilt, 0.6f);
}
