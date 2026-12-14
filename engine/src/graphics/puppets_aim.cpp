// Aiming with the body: the back turns until the gun points where the player aims (puppets_internal.h).
#include "puppets_internal.h"
#include <algorithm>
#include <cmath>

namespace puppets_detail {

void raise_gun(Animator& a, int hand, int support, float pitch, float weight) {
    if (hand < 0 || support < 0 || weight <= 0) return;
    int top = a.find_joint("Head");  // its neck's three below: the back
    for (int k = 0; k < 2 && top >= 0; k++) top = a.parent(top);
    std::vector<int> back;
    for (int j = top; j >= 0 && a.parent(j) >= 0 && back.size() < 3; j = a.parent(j)) back.insert(back.begin(), j);
    const float want[3] = {0, std::sin(pitch), std::cos(pitch)};
    for (size_t k = 0; k < back.size(); k++) {
        const auto h = a.joint(hand), s = a.joint(support);
        float now[3], n = 0;
        for (int i = 0; i < 3; i++) now[i] = s[size_t(12 + i)] - h[size_t(12 + i)], n += now[i] * now[i];
        n = std::sqrt(n);
        if (n < 1e-4f) return;
        for (float& v : now) v /= n;
        // The turn from 'now' to 'want', this joint's share of what is left.
        const float axis[3] = {now[1] * want[2] - now[2] * want[1], now[2] * want[0] - now[0] * want[2], now[0] * want[1] - now[1] * want[0]};
        const float sine = std::sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
        if (sine < 1e-4f) return;
        const float angle = std::atan2(sine, now[0] * want[0] + now[1] * want[1] + now[2] * want[2]);
        const float half = angle / float(back.size() - k) * weight / 2;
        const float u = std::sin(half) / sine, q[4] = {axis[0] * u, axis[1] * u, axis[2] * u, std::cos(half)};
        float r[4], out[4];
        a.rotation(back[k], r);
        out[0] = q[3] * r[0] + q[0] * r[3] + q[1] * r[2] - q[2] * r[1];
        out[1] = q[3] * r[1] - q[0] * r[2] + q[1] * r[3] + q[2] * r[0];
        out[2] = q[3] * r[2] + q[0] * r[1] - q[1] * r[0] + q[2] * r[3];
        out[3] = q[3] * r[3] - q[0] * r[0] - q[1] * r[1] - q[2] * r[2];
        a.set_rotation(back[k], out);
    }
}

void find_tip(const Mesh& item, const Mat4& placed, double tip[3]) {
    auto ahead = [&](const Vertex& v) { return placed.m[2] * v.pos[0] + placed.m[6] * v.pos[1] + placed.m[10] * v.pos[2]; };
    float most = -1e9f, low[3] = {1e9f, 1e9f, 1e9f}, high[3] = {-1e9f, -1e9f, -1e9f};
    for (const Vertex& v : item.vertices) most = std::max(most, ahead(v));
    for (const Vertex& v : item.vertices)
        if (ahead(v) > most - 0.01f)
            for (int i = 0; i < 3; i++) low[i] = std::min(low[i], v.pos[i]), high[i] = std::max(high[i], v.pos[i]);
    for (int i = 0; i < 3 && !item.vertices.empty(); i++) tip[i] = (low[i] + high[i]) / 2;
}

Mat4 inverse(const Mat4& m) {
    Mat4 r;
    const float s = m.m[0] * m.m[0] + m.m[1] * m.m[1] + m.m[2] * m.m[2];
    for (int c = 0; c < 3; c++)
        for (int l = 0; l < 3; l++) r.m[c * 4 + l] = m.m[l * 4 + c] / s;
    for (int l = 0; l < 3; l++) r.m[12 + l] = -(r.m[l] * m.m[12] + r.m[4 + l] * m.m[13] + r.m[8 + l] * m.m[14]);
    return r;
}

}  // namespace puppets_detail
