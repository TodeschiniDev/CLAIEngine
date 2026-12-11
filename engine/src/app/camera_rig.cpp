#include "camera_rig.h"
#include <algorithm>
#include <cmath>

namespace {

const Object* find(const World& w, const std::string& name) {
    for (const Object& x : w.state.objects)
        if (x.name == name) return &x;
    return nullptr;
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
    view.target[0] = float(p.x) + right[0] * float(cfg.shoulder);
    view.target[1] = float(p.y + cfg.height);
    view.target[2] = float(p.z) + right[2] * float(cfg.shoulder);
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
    if (in_the_way && (posing || (wall && blocker == wall->body)))
        for (float t = tilt + 0.1f; t <= 1.25f; t += 0.05f)
            if (hit_at(t) < 0) {
                need = t - tilt;
                break;
            }
    over += (need - over) * std::min(1.0f, dt * (need > over ? 6 : 1.5f));  // up quickly, back down gently
    view.target[1] += lift;
    const double hit = hit_at(std::min(1.25f, tilt + over));
    if (hit >= 0) view.distance = std::max(0.4f, zoom * float(hit) - 0.25f);  // in front of what is in the way
    return true;
}
