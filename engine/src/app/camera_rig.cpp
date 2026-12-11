#include "camera_rig.h"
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

constexpr float ROOM = 0.3f;
constexpr float TIGHT = 1.2f;  // less room than this behind the character: the eye goes up  // the picture starts 0.25 m ahead of the eye and is about that wide: keep walls off it

// The eye's own right and up (unit), from where it looks.
void axes(const View& view, const float eye[3], float side[3], float up[3]) {
    float ahead[3] = {view.target[0] - eye[0], view.target[1] - eye[1], view.target[2] - eye[2]};
    const float n = std::sqrt(ahead[0] * ahead[0] + ahead[1] * ahead[1] + ahead[2] * ahead[2]);
    for (float& a : ahead) a /= n > 0 ? n : 1;
    side[0] = std::cos(view.yaw), side[1] = 0, side[2] = -std::sin(view.yaw);
    up[0] = side[1] * ahead[2] - side[2] * ahead[1], up[1] = side[2] * ahead[0] - side[0] * ahead[2];
    up[2] = side[0] * ahead[1] - side[1] * ahead[0];
}

std::string text(const Object& o, const char* name) {
    auto it = o.values.find(name);
    return it != o.values.end() && it->second.text ? it->second.str : std::string();
}

}  // namespace

bool CameraRig::update(View& view, const World& w, const Controls& c, float dt, const Smoothing* smooth, const float* hips) {
    const FollowCamera& cfg = w.camera;
    if (cfg.follow.empty()) return false;
    const Object* o = find(w, cfg.follow);
    if (!o) return true;  // followed object gone: keep the last view
    if (zoom < 0) zoom = float(cfg.distance);
    zoom = std::clamp(zoom * std::pow(0.9f, c.wheel), 1.5f, 15.0f);
    // Right (stick, E, mouse) turns the view clockwise, as seen from above.
    view.yaw -= c.mouse_dx * 0.004f + dt * 1.8f * (float(c.turn_right) - float(c.turn_left) + c.turn);
    if (tilt < -5) tilt = view.tilt;
    tilt = std::clamp(tilt + c.mouse_dy * 0.003f + dt * 1.2f * c.look, -0.35f, 1.25f);

    const Vector3 p = smooth ? smooth->position(w, *o) : w.physics.position(o->body);
    const bool posing = hips && !text(*o, "pose").empty();
    const float want = posing ? std::max(0.0f, hips[1] - float(p.y)) : 0.0f;  // the hips stand at the body's middle
    lift += (want - lift) * std::min(1.0f, dt * (posing ? 9 : 2));            // after the pose: down slowly
    const float right[3] = {std::cos(view.yaw), 0, -std::sin(view.yaw)};
    // Over the shoulder, but never inside a wall the character leans on (the eye's checks start there).
    float shoulder = float(cfg.shoulder);
    const Vector3 middle{p.x, p.y + cfg.height, p.z};
    if (shoulder > 0) {
        const double h = w.physics.raycast(middle, {p.x + right[0] * (shoulder + ROOM), middle.y, p.z + right[2] * (shoulder + ROOM)}, nullptr, o->body);
        if (h >= 0) shoulder = std::max(0.0f, float(h) * (shoulder + ROOM) - ROOM);
    }
    view.target[0] = float(p.x) + right[0] * shoulder;
    view.target[1] = float(p.y + cfg.height);
    view.target[2] = float(p.z) + right[2] * shoulder;
    view.distance = zoom;

    // Over a wall: during a pose (climbing it), and after while the piece the game names in the value
    // "camera_over" stands between the eye and the character, the eye rises over it instead of coming in
    // against it. Measured from the character's own height (where it will be), so it starts rising in time.
    float eye[3];
    auto hit_at = [&](float t, uint32_t* body = nullptr) {
        view.tilt = t;
        view.eye(eye);
        return w.physics.raycast({view.target[0], view.target[1], view.target[2]}, {eye[0], eye[1], eye[2]}, body);
    };
    const Object* wall = find(w, text(*o, "camera_over"));
    uint32_t blocker = PhysicsWorld::NO_BODY;
    const bool in_the_way = hit_at(tilt, &blocker) >= 0;
    float need = 0;
    // Also with a wall right behind (no room for the eye between it and the character): from higher up.
    auto room = [&](float t) { const double h = hit_at(t); return h < 0 ? zoom : zoom * float(h); };
    const bool cramped = in_the_way && room(tilt) < TIGHT;
    if (in_the_way && (posing || (wall && blocker == wall->body) || cramped)) {
        float best = room(tilt), best_t = tilt;  // nothing clear (a tall wall right behind): the most room there is
        for (float t = tilt + 0.1f; t <= 1.25f; t += 0.05f) {
            const float r = room(t);
            if (cramped && !posing ? r >= std::min(zoom, TIGHT + 0.5f) : r >= zoom) {
                best_t = t;
                break;
            }
            if (r > best + 0.05f) best = r, best_t = t;
        }
        need = best_t - tilt;
    }
    over += (need - over) * std::min(1.0f, dt * (need > over ? 6 : 1.5f));  // up quickly, back down gently
    view.target[1] += lift;
    // The picture has a size: rays to the eye and to the four corners around it (ROOM), the closest wins.
    view.tilt = std::min(1.25f, tilt + over);
    view.eye(eye);
    float side[3], up[3];
    axes(view, eye, side, up);
    const Vector3 from{view.target[0], view.target[1], view.target[2]};
    double hit = 1;
    for (int k = 0; k < 5; k++) {
        const float s = k == 0 ? 0.0f : ROOM * (k % 2 ? 1.0f : -1.0f);
        const float* a = k < 3 ? side : up;
        const double h = w.physics.raycast(from, {eye[0] + a[0] * s, eye[1] + a[1] * s, eye[2] + a[2] * s}, nullptr, o->body);
        if (h >= 0) hit = std::min(hit, h);
    }
    if (hit < 1) view.distance = std::max(0.4f, zoom * float(hit) - ROOM);  // in front of what is in the way
    // Still a wall against a side of the picture (sliding along it): move the view off it.
    view.eye(eye);
    for (int k = 0; k < 4; k++) {
        const float* a = k < 2 ? side : up;
        const float s = k % 2 ? -1.0f : 1.0f;
        const double h = w.physics.raycast({eye[0], eye[1], eye[2]}, {eye[0] + a[0] * s * ROOM, eye[1] + a[1] * s * ROOM, eye[2] + a[2] * s * ROOM},
                                                nullptr, o->body);
        if (h < 0) continue;
        const float push = (1 - float(h)) * ROOM * -s;
        for (int i = 0; i < 3; i++) view.target[i] += a[i] * push, eye[i] += a[i] * push;
    }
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
