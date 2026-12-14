// Aiming on screen: the crosshair, the streaks of shots, and the command that says where the player aims.
#include "scene.h"
#include <cmath>
#include <cstdio>

namespace {

double number(const Object& o, const std::string& name) {
    auto it = o.values.find(name);
    return it == o.values.end() || it->second.text ? 0 : it->second.number;
}

}  // namespace

std::string aim_command(const PlayerInput& c, const View& v) {
    if (!c.aim) return "";
    float eye[3], d[3], n = 0;
    v.eye(eye);
    for (int i = 0; i < 3; i++) d[i] = v.target[i] - eye[i], n += d[i] * d[i];
    n = std::sqrt(n);
    char b[160];
    std::snprintf(b, sizeof b, "aim %.3f %.3f %.3f %.5f %.5f %.5f %d", eye[0], eye[1], eye[2], d[0] / n, d[1] / n, d[2] / n, c.fire ? 1 : 0);
    return b;
}

void add_crosshair(const World& m, int width, int height, Overlay& out) {
    for (const Object& o : m.state.objects) {
        if (m.crosshair.object.empty() || o.name != m.crosshair.object || number(o, m.crosshair.value) == 0) continue;
        const float u = std::fmax(1.0f, std::round(float(height) / 540)), x = float(width) / 2, y = float(height) / 2;
        const float gap = 3 * u + float(std::tan(number(o, m.crosshair.spread) * 0.0174533) / std::tan(FIELD_OF_VIEW / 2)) * y;
        const double hit = number(o, m.crosshair.hit);
        auto bar = [&](float cx, float cy, float w, float h) {
            out.rects.push_back({cx - w / 2 - 1, cy - h / 2 - 1, w + 2, h + 2, {0, 0, 0, 0.5f}});  // seen over anything
            Overlay::Rect r{cx - w / 2, cy - h / 2, w, h, {1, 1, 1, 0.95f}};
            if (hit > 0) r.color[1] = hit > 1 ? 0.1f : 0.6f, r.color[2] = 0.05f;
            out.rects.push_back(r);
        };
        const float l = 6 * u, t = 1.5f * u;
        bar(x - gap - l / 2, y, l, t), bar(x + gap + l / 2, y, l, t), bar(x, y - gap - l / 2, t, l), bar(x, y + gap + l / 2, t, l);
        bar(x, y, t, t);
    }
}

void add_traces(const World& m, const SceneMeshes& meshes, const TipOf& tip, std::vector<DrawItem>& scene) {
    for (Trace t : m.traces) {
        if (m.state.step < t.born || m.state.step > t.until) continue;
        if (float at[3]; !t.holder.empty() && tip(t.holder, at)) {
            const bool ball = t.from.x == t.to.x && t.from.y == t.to.y && t.from.z == t.to.z;
            t.from = {at[0], at[1], at[2]};
            if (ball) t.to = t.from;
        }
        DrawItem d;
        const float mid[3] = {float(t.from.x + t.to.x) / 2, float(t.from.y + t.to.y) / 2, float(t.from.z + t.to.z) / 2};
        float z[3] = {float(t.to.x) - mid[0], float(t.to.y) - mid[1], float(t.to.z) - mid[2]};  // half the line
        const float half = std::sqrt(z[0] * z[0] + z[1] * z[1] + z[2] * z[2]), flat = std::hypot(z[0], z[2]);
        const float upright[4] = {0, 0, 0, 1};
        d.mesh = half < 0.001f ? meshes.sphere : meshes.cube;
        d.model = Mat4::object(mid, upright, t.size);
        if (half >= 0.001f) {
            const float x[3] = {flat > 0.001f ? z[2] / flat : 1, 0, flat > 0.001f ? -z[0] / flat : 0};
            const float y[3] = {(z[1] * x[2] - z[2] * x[1]) / half, (z[2] * x[0] - z[0] * x[2]) / half, (z[0] * x[1] - z[1] * x[0]) / half};
            for (int i = 0; i < 3; i++) d.model.m[i] = x[i] * t.size, d.model.m[4 + i] = y[i] * t.size, d.model.m[8 + i] = z[i];
        }
        for (int i = 0; i < 3; i++) d.color[i] = t.color[i];
        d.glow = 1, d.shadow = false;
        scene.push_back(d);
    }
}
