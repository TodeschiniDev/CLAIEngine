#include "steering.h"
#include <algorithm>
#include <cmath>

namespace {

float number(const World& w, const char* field, double fallback) {
    auto f = w.steering.tuned.find(field);
    if (f == w.steering.tuned.end()) return float(fallback);
    auto v = w.tuning.find(f->second);
    return v == w.tuning.end() || v->second.text ? float(fallback) : float(v->second.number);
}

}  // namespace

void shape_stick(const float raw[2], float dead, float curve, float out[2]) {
    constexpr float FULL = 0.96f;  // many sticks never quite reach 1
    const float len = std::hypot(raw[0], raw[1]), still = std::clamp(dead, 0.0f, 0.9f);
    out[0] = out[1] = 0;
    if (len <= still || len < 1e-4f) return;
    const float go = std::pow(std::min(1.0f, (len - still) / (FULL - still)), std::max(0.2f, curve));
    out[0] = raw[0] / len * go, out[1] = raw[1] / len * go;
}

void read_sticks(Controls& c, const World& w) {
    if (!c.gamepad_connected) return;
    const Steering& s = w.steering;
    float walk[2], view[2];
    shape_stick(c.pad_left, number(w, "pad_dead", s.pad_dead), 1, walk);
    shape_stick(c.pad_right, number(w, "pad_dead_camera", s.pad_dead_camera), number(w, "pad_curve", s.pad_curve), view);
    c.player[1].stick[0] = walk[0], c.player[1].stick[1] = -walk[1];
    c.turn = view[0], c.look = view[1];
}

Turned turned(const Controls& c, const World& w, float dt, float aimed) {
    const Steering& s = w.steering;
    const auto shared = w.camera.tuned.find("aim_turn");  // camera{ aim_turn }, for levels without controls{ mouse, pad }
    double both = w.camera.aim_turn;
    if (shared != w.camera.tuned.end())
        if (auto v = w.tuning.find(shared->second); v != w.tuning.end() && !v->second.text) both = v->second.number;
    auto slow = [&](const char* field, double own) {
        const float part = number(w, field, own);
        return 1 + ((part < 0 ? float(both) : part) - 1) * aimed;
    };
    const float mouse = slow("mouse_aim", s.mouse_aim), pad = slow("pad_aim", s.pad_aim) * dt * 0.0174533f;
    Turned t;
    t.right = mouse * (c.mouse_dx * 0.004f * number(w, "mouse_turn", s.mouse_turn) + dt * 1.8f * (float(c.turn_right) - float(c.turn_left))) +
              pad * number(w, "pad_turn", s.pad_turn) * c.turn;
    t.down = mouse * c.mouse_dy * 0.003f * number(w, "mouse_tilt", s.mouse_tilt) + pad * number(w, "pad_tilt", s.pad_tilt) * c.look;
    return t;
}
