#include "camera_rig.h"
#include <algorithm>
#include <cmath>

bool CameraRig::update(View& view, const World& w, const Controls& c, float dt, const Smoothing* smooth) {
    const FollowCamera& cfg = w.camera;
    if (cfg.follow.empty()) return false;
    const Object* o = nullptr;
    for (const Object& x : w.state.objects)
        if (x.name == cfg.follow) o = &x;
    if (!o) return true;  // followed object gone: keep the last view
    if (zoom < 0) zoom = float(cfg.distance);
    zoom = std::clamp(zoom * std::pow(0.9f, c.wheel), 1.5f, 15.0f);
    // Right (stick, E, mouse) turns the view clockwise, as seen from above.
    view.yaw -= c.mouse_dx * 0.004f + dt * 1.8f * (float(c.turn_right) - float(c.turn_left) + c.turn);
    view.tilt = std::clamp(view.tilt + c.mouse_dy * 0.003f + dt * 1.2f * c.look, -0.35f, 1.25f);

    const Vector3 p = smooth ? smooth->position(w, *o) : w.physics.position(o->body);
    const float right[3] = {std::cos(view.yaw), 0, -std::sin(view.yaw)};
    view.target[0] = float(p.x) + right[0] * float(cfg.shoulder);
    view.target[1] = float(p.y + cfg.height);
    view.target[2] = float(p.z) + right[2] * float(cfg.shoulder);
    view.distance = zoom;
    float eye[3];
    view.eye(eye);
    const double hit = w.physics.raycast({view.target[0], view.target[1], view.target[2]}, {eye[0], eye[1], eye[2]});
    if (hit >= 0) view.distance = std::max(0.4f, zoom * float(hit) - 0.25f);  // in front of what is in the way
    return true;
}
