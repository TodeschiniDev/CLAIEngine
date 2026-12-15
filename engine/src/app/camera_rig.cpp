#include "camera_rig.h"
#include "contact.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace {

const Object* find(const World& w, const std::string& name) {
    for (const Object& x : w.state.objects)
        if (x.name == name) return &x;
    return nullptr;
}

constexpr float ROOM = 0.27f;  // the eye is a ball: the picture starts 0.25 m ahead of it and is about that wide
constexpr float SKIN = 0.02f;  // over the shoulder, stop this short of touching: the way back starts there
constexpr float SIDEWAYS = 0.14f;  // radians: how far ahead of a turn the room is looked at
constexpr float TIGHT = 1.2f;  // less room than this behind the character: the eye goes up
constexpr float RIDE = 9.0f, FALL = 12.0f;  // 1/s: how tightly the eye follows the body up and down a wall it goes through
constexpr float CLOSE = 2.0f;  // closer than this: less over the shoulder, and aiming lower, to keep the body in view

// The eye's own right and up (unit), from where it looks.
void axes(const View& view, const float eye[3], float side[3], float up[3]) {
    float ahead[3] = {view.target[0] - eye[0], view.target[1] - eye[1], view.target[2] - eye[2]};
    const float n = std::sqrt(ahead[0] * ahead[0] + ahead[1] * ahead[1] + ahead[2] * ahead[2]);
    for (float& a : ahead) a /= n > 0 ? n : 1;
    side[0] = std::cos(view.yaw), side[1] = 0, side[2] = -std::sin(view.yaw);
    up[0] = side[1] * ahead[2] - side[2] * ahead[1], up[1] = side[2] * ahead[0] - side[0] * ahead[2];
    up[2] = side[0] * ahead[1] - side[1] * ahead[0];
}

// A camera{} number, or the tunable it names (changed in the panel: valid at once).
float number(const World& w, const char* field, double fallback) {
    auto f = w.camera.tuned.find(field);
    if (f == w.camera.tuned.end()) return float(fallback);
    auto v = w.tuning.find(f->second);
    return v == w.tuning.end() || v->second.text ? float(fallback) : float(v->second.number);
}

std::string text(const Object& o, const char* name) {
    auto it = o.values.find(name);
    return it != o.values.end() && it->second.text ? it->second.str : std::string();
}

// How far the eye's ball goes from 'from' along 'dir' (unit), up to 'most' meters. Starting against something
// (crossing a window, its frame touches the ball): a thin ray instead, stopping ROOM before what it finds.
float clear(const World& w, const float from[3], const float dir[3], float most, uint32_t own, uint32_t* body = nullptr,
            const std::vector<uint32_t>& also = {}) {
    const Vector3 a{from[0], from[1], from[2]}, b{from[0] + dir[0] * most, from[1] + dir[1] * most, from[2] + dir[2] * most};
    const double ball = w.physics.spherecast(a, b, ROOM, body, own, also);
    if (ball < 0) return most;
    if (ball > 0) return most * float(ball);
    const double ray = w.physics.raycast(a, b, body, own, also);
    return ray < 0 ? most : std::max(0.0f, most * float(ray) - ROOM);
}

bool among(const std::vector<uint32_t>& bodies, uint32_t b) { return std::find(bodies.begin(), bodies.end(), b) != bodies.end(); }

}  // namespace

// Whether the eye still ignores the wall: yes during the pose, then while the wall is between it and the head
// (it ends without a jump: with nothing between, the wall counts again and changes nothing).
bool CameraRig::ignore_wall(const World& w, const Object& o, const float head[3], const float eye[3]) {
    Slab slab;
    if (!slab_of(w, text(o, "camera_through"), 0, slab)) return false;
    const bool before = !wall.empty();
    wall = slab.bodies, wall_top = slab.top;
    wall.insert(wall.end(), corners.begin(), corners.end());
    if (!text(o, "pose").empty()) return true;
    if (!before) return false;
    float dir[3] = {eye[0] - head[0], eye[1] - head[1], eye[2] - head[2]};
    const float n = std::sqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
    for (float& d : dir) d /= n > 0 ? n : 1;
    uint32_t hit = PhysicsWorld::NO_BODY;
    clear(w, head, dir, n, o.body, &hit);
    return hit != PhysicsWorld::NO_BODY;  // something else in front of the wall: not over yet
}

// Turning past a corner of the place just left or entered: that other wall is gone through as well.
void CameraRig::add_corners(const World& w, const Object& o, const float head[3], const float dir[3], float most) {
    uint32_t hit = PhysicsWorld::NO_BODY;
    clear(w, head, dir, most, o.body, &hit, wall);
    if (hit == PhysicsWorld::NO_BODY) return;
    Slab crossed, other;
    for (const Object& x : w.state.objects)
        if (x.body == hit && slab_of(w, text(o, "camera_through"), 0, crossed) && slab_of(w, x.name, 0, other) && corner(crossed, other)) {
            corners.insert(corners.end(), other.bodies.begin(), other.bodies.end());
            wall.insert(wall.end(), other.bodies.begin(), other.bodies.end());
            return;
        }
}

// The opening in the wall: while it hides the body; the whole view when the eye is about to go through it.
void CameraRig::open(View& view, const World& w, const Object& o, const float body[3], float dt) {
    float eye[3], ahead[3], n = 0;
    view.eye(eye);
    bool hidden = false;
    for (float h : {-0.5f, 0.1f, 0.7f}) {
        uint32_t hit = PhysicsWorld::NO_BODY;
        w.physics.raycast({body[0], body[1] + h, body[2]}, {eye[0], eye[1], eye[2]}, &hit, o.body);
        hidden = hidden || among(wall, hit);
    }
    for (int i = 0; i < 3; i++) ahead[i] = body[i] - eye[i], n += ahead[i] * ahead[i];
    n = std::sqrt(n);
    float before = n;  // meters from the eye to the wall, toward the body
    for (float& a : ahead) a /= n > 0 ? n : 1;
    uint32_t hit = PhysicsWorld::NO_BODY;
    const double f = w.physics.raycast({eye[0], eye[1], eye[2]}, {body[0], body[1], body[2]}, &hit, o.body);
    if (f >= 0 && among(wall, hit)) before = n * float(f);
    opening += std::clamp((hidden ? 1.0f : 0.0f) - opening, -dt * 5, dt * 5);
    view.cut = opening;
    const float wider = 1 + 8 * std::clamp((1.6f - before) / 1.2f, 0.0f, 1.0f);
    view.cut_wide = 1.7f * wider, view.cut_tall = 1.6f * wider;
    for (int i = 0; i < 3; i++) view.cut_at[i] = body[i];
}

// The order: 1 the player's turn and tilt; 2 the head (rises with a climb) and which shoulder; 3 over what is in the way, when the
// game or the lack of room asks; 4 over the shoulder; 5 back from there; 6 aim. Only 'clear' says where the eye
// may be, so every place between the head and the eye is free by construction.
bool CameraRig::update(View& view, const World& w, const Controls& c, float dt, const Smoothing* smooth, const float* hips) {
    const FollowCamera& cfg = w.camera;
    if (cfg.follow.empty()) return false;
    const Object* o = find(w, cfg.follow);
    if (!o) return true;  // followed object gone: keep the last view
    zoom = std::clamp(zoom * std::pow(0.9f, c.wheel), 0.35f, 1.5f);
    auto aiming = o->values.find("aiming");
    const bool aim = aiming != o->values.end() && !aiming->second.text && aiming->second.number != 0;
    auto low = o->values.find("camera_lower");
    lower += ((low != o->values.end() && !low->second.text ? float(low->second.number) : 0) - lower) * std::min(1.0f, dt * 8);
    aimed += ((aim ? 1.0f : 0.0f) - aimed) * std::min(1.0f, dt * 12);
    const float usual = number(w, "distance", cfg.distance) * zoom, close = number(w, "aim_distance", cfg.aim_distance);
    const float far = close > 0 ? usual + (std::min(close, usual) - usual) * aimed : usual;
    const Turned hand = turned(c, w, dt, aimed);
    const float top = number(w, "top", cfg.top);
    const float up_most = number(w, "tilt_up", cfg.tilt_up) * 0.0174533f, height = number(w, "height", cfg.height) - lower;
    const float shoulder = number(w, "shoulder", cfg.shoulder);
    // Never higher than 'top' over the head: tilting up brings it closer instead (no view over a wall).
    auto reach = [&](float t) { return t > 0.01f ? std::max(0.4f, std::min(far, top / std::sin(t))) : far; };

    // 1. Right (stick, mouse) turns the view clockwise, as seen from above.
    view.yaw -= hand.right;
    if (tilt < -5) tilt = view.tilt;
    kick(*o, dt, hand.down);
    const float aside = push_side * std::min(1.0f, dt * 30);
    view.yaw -= aside, push_side -= aside;
    tilt = std::clamp(tilt + hand.down, -number(w, "tilt_down", cfg.tilt_down) * 0.0174533f, up_most);

    // 2. The head: on the body's axis, so the ball starts free of the walls the character leans on.
    Vector3 p = smooth ? smooth->position(w, *o) : w.physics.position(o->body);
    float len = 0;  // a peek around a corner: the head moves there, smoothly, as far as it is free
    for (int i = 0; i < 2; i++) {
        auto v = o->values.find(i ? "camera_peek_z" : "camera_peek_x");
        peek[i] += ((v != o->values.end() && !v->second.text ? float(v->second.number) : 0) - peek[i]) * std::min(1.0f, dt * 6);
        len += peek[i] * peek[i];
    }
    if ((len = std::sqrt(len)) > 0.01f) {
        const float from[3] = {float(p.x), float(p.y) + number(w, "height", cfg.height) - lower, float(p.z)};
        const float dir[3] = {peek[0] / len, 0, peek[1] / len}, free = clear(w, from, dir, len, o->body);
        p.x += dir[0] * free, p.z += dir[2] * free;
    }
    const bool posing = hips && !text(*o, "pose").empty();
    const float risen = posing ? std::max(0.0f, hips[1] - float(p.y)) : 0.0f;  // the hips stand at the body's middle
    const float stand = float(p.y) + height;
    float at[3], eye[3];
    view.eye(eye);
    at[0] = float(p.x), at[1] = stand + lift, at[2] = float(p.z);
    const bool through = ignore_wall(w, *o, at, eye);
    if (!through) wall.clear(), corners.clear(), ride = stand + lift, speed = 0;
    lift += (risen - lift) * std::min(1.0f, dt * (posing ? 9 : 2));            // after the pose: down slowly
    if (through) {  // up and down with the body, rounded; not as high as it goes: less way down, it stays on screen
        const float to = std::max(stand, std::min(stand + risen, wall_top + 0.2f));
        const float k = to < ride ? FALL : RIDE;
        speed += ((to - ride) * k * k - 2 * k * speed) * dt, ride += speed * dt;
        lift = ride - stand;
    }
    const float right[3] = {std::cos(view.yaw), 0, -std::sin(view.yaw)};
    auto beside = [&](float s, float up, float at[3]) {
        at[0] = float(p.x) + right[0] * s, at[1] = float(p.y) + height + up, at[2] = float(p.z) + right[2] * s;
    };
    if (through && opening > 0) {
        beside(0, lift, at);
        for (float turned : {0.0f, SIDEWAYS, -SIDEWAYS}) {
            const float yaw = view.yaw + turned, dir[3] = {std::cos(tilt) * std::sin(yaw), std::sin(tilt), std::cos(tilt) * std::cos(yaw)};
            add_corners(w, *o, at, dir, reach(tilt));
        }
    }
    auto back_from = [&](const float at[3], float t, uint32_t* body = nullptr, float turned = 0) {
        const float yaw = view.yaw + turned;
        const float dir[3] = {std::cos(t) * std::sin(yaw), std::sin(t), std::cos(t) * std::cos(yaw)};
        return clear(w, at, dir, reach(t), o->body, body, wall);
    };
    // How far over that shoulder (1 right, -1 left) there is room.
    auto room_beside = [&](float way, float up) {
        beside(0, up, at);
        const float dir[3] = {right[0] * way, 0, right[2] * way};
        return shoulder > 0 ? std::max(0.0f, clear(w, at, dir, shoulder + SKIN, o->body, nullptr, wall) - SKIN) : 0.0f;
    };
    // The place across the shoulders with room behind it, also a little to both sides (a wall about to come in):
    // the right one if it has; else the nearest to it that does (a wall on the right: over the left one).
    const float room_right = room_beside(1, lift), room_left = room_beside(-1, lift);
    float place = room_right, most = -1;
    for (int k = 0; k < 5 && shoulder > 0; k++) {
        const float s = room_right - (room_right + room_left) * float(k) / 4;
        beside(s, lift, at);
        const float r = std::min({back_from(at, tilt), back_from(at, tilt, nullptr, SIDEWAYS), back_from(at, tilt, nullptr, -SIDEWAYS)});
        if (r > most + 0.1f) most = r, place = s;
        if (r >= reach(tilt) * 0.8f) break;
    }

    if (back < 0) side = place, back = far;  // first frame: in place at once

    // 3. Over a wall: during a pose (climbing it), after it while the piece the game names in the value "camera_over"
    // is in the way, and with a wall right behind. Measured from the standing head, so it starts rising in time.
    beside(side, 0, at);
    uint32_t blocker = PhysicsWorld::NO_BODY;
    const Object* over_it = find(w, text(*o, "camera_over"));
    const float room = back_from(at, tilt, &blocker);
    const bool cramped = room < std::min(TIGHT, reach(tilt) - 0.01f);
    float best = room, best_t = tilt;  // nothing clear (a tall wall right behind): the most room there is
    if (room < reach(tilt) - 0.01f && ((posing && !through) || (over_it && blocker == over_it->body) || cramped))
        for (float t = tilt + 0.05f; t <= up_most; t += 0.05f) {
            const float r = back_from(at, t);
            if (r > best + 0.05f) best = r, best_t = t;
            if (cramped && !posing ? r >= std::min(reach(t), TIGHT + 0.5f) : r >= reach(t)) {
                best_t = t;
                break;
            }
        }
    over += (best_t - tilt - over) * std::min(1.0f, dt * (best_t - tilt > over ? 6 : 1.5f));  // up quickly, down gently
    const float t = std::min(up_most, tilt + over);

    // 4 and 5. Coming in is at once (never behind a wall); going out again is gentle.
    const float gently = std::min(1.0f, dt * 6);
    side = std::clamp(side + (place * std::min(1.0f, back / CLOSE) - side) * gently, -room_left, room_right);
    beside(side, lift, at);
    const float free = back_from(at, t);
    back = std::min(free, back + (free - back) * gently);

    // 6. The eye stays where it is; very close it looks at the chest, not over the head.
    const float near = 1 - std::clamp((back - 0.4f) / (CLOSE - 0.4f), 0.0f, 1.0f);
    const float across = back * std::cos(t), above = back * std::sin(t) + near * 0.6f * height;
    for (int k = 0; k < 3; k++) view.target[k] = at[k];
    view.target[1] -= near * 0.6f * height;
    view.distance = std::max(0.05f, std::sqrt(across * across + above * above));
    view.tilt = std::atan2(above, across);
    const float body[3] = {float(p.x), float(p.y) + risen, float(p.z)};
    open(view, w, *o, body, dt);
    return true;
}

std::string camera_room(const View& view, const World& w) {
    const Object* me = find(w, w.camera.follow);  // its own character is not in the way
    const uint32_t skip = me ? me->body : PhysicsWorld::NO_BODY;
    float eye[3];
    view.eye(eye);
    const char* names[6] = {"direita", "esquerda", "cima", "baixo", "frente", "tras"};
    float right[3], up[3];
    axes(view, eye, right, up);
    float ahead[3] = {view.target[0] - eye[0], view.target[1] - eye[1], view.target[2] - eye[2]};
    const float n = std::sqrt(ahead[0] * ahead[0] + ahead[1] * ahead[1] + ahead[2] * ahead[2]);
    for (float& x : ahead) x /= n > 0 ? n : 1;
    const float* axis[3] = {right, up, ahead};
    std::string out = "folga do olho:";
    float least = 1;
    for (int k = 0; k < 6; k++) {
        const float* a = axis[k / 2];
        const float s = k % 2 ? -1.0f : 1.0f;
        const double hit = w.physics.raycast({eye[0], eye[1], eye[2]}, {eye[0] + s * a[0], eye[1] + s * a[1], eye[2] + s * a[2]}, nullptr, skip);
        if (hit >= 0) {
            char b[48];
            std::snprintf(b, sizeof b, " %s %.2f", names[k], hit);
            out += b;
            if (k != 5) least = std::min(least, float(hit));  // behind the eye is out of the picture
        }
    }
    char b[64];
    std::snprintf(b, sizeof b, "; menor (sem tras) %.2f m%s", least, least < 0.25f ? " (DENTRO: imagem corta)" : "");
    out += b;
    if (w.physics.raycast({view.target[0], view.target[1], view.target[2]}, {eye[0], eye[1], eye[2]}, nullptr, skip) >= 0)
        out += "; ALGO ENTRE o personagem e o olho";
    return out;
}

std::string CameraRig::turn(View& view, const std::string& line) {
    float deg = 0;
    if (std::sscanf(line.c_str(), "camera giro %f", &deg) == 1) return view.yaw = deg * 0.0174533f, "camera virada";
    if (std::sscanf(line.c_str(), "camera inclina %f", &deg) == 1) return tilt = deg * 0.0174533f, "camera inclinada (o jogo limita)";
    return "erro: use camera, camera giro <graus> ou camera inclina <graus>";
}
