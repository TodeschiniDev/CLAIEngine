// The owner's test shapes (gizmo{}): a soldier's sight cone, a noise circle, a throw's path... as see-through
// filled shapes with a brighter rim (Overlay::veil), while their test switch is on. Picture only.
#include "scene.h"
#include <algorithm>
#include <cmath>

namespace {

constexpr float FILL = 0.1f, RIM = 0.5f, LIFT = 0.06f;  // transparency inside and at the edge; meters over the ground

double number(const Object& o, const std::string& name, double fallback) {
    if (name.empty()) return fallback;
    auto it = o.values.find(name);
    return it == o.values.end() || it->second.text ? fallback : it->second.number;
}

void triangle(std::vector<VeilVertex>& out, const float a[3], const float b[3], const float c[3], const float rgb[3], float alpha) {
    for (const float* p : {a, b, c}) {
        VeilVertex v;
        for (int i = 0; i < 3; i++) v.pos[i] = p[i], v.color[i] = rgb[i];
        v.color[3] = alpha;
        out.push_back(v);
    }
}

// A flat piece of a circle around (cx, cz) from angle 'from' to 'to' (0 = +z), on the ground: height(x, z).
template <class Height>
void wedge(std::vector<VeilVertex>& out, float cx, float cz, float range, float from, float to, const float rgb[3], Height height, bool filled = true) {
    const int rings = std::clamp(int(range / 1.5f), 1, 24), arc = std::clamp(int((to - from) * range / 1.2f), 6, 96);
    const float rim = std::min(0.12f, range * 0.2f);
    auto at = [&](float r, float a, float* p) {
        p[0] = cx + r * std::sin(a), p[2] = cz + r * std::cos(a), p[1] = height(p[0], p[2]);
    };
    for (int k = 0; k < arc; k++) {
        const float a0 = from + (to - from) * float(k) / float(arc), a1 = from + (to - from) * float(k + 1) / float(arc);
        for (int i = 0; i < rings && filled; i++) {
            const float r0 = (range - rim) * float(i) / float(rings), r1 = (range - rim) * float(i + 1) / float(rings);
            float p[4][3];
            at(r0, a0, p[0]), at(r1, a0, p[1]), at(r1, a1, p[2]), at(r0, a1, p[3]);
            if (i > 0) triangle(out, p[0], p[1], p[2], rgb, FILL);
            triangle(out, p[0], p[2], p[3], rgb, FILL);
        }
        float e[4][3];  // the rim
        at(range - rim, a0, e[0]), at(range, a0, e[1]), at(range, a1, e[2]), at(range - rim, a1, e[3]);
        triangle(out, e[0], e[1], e[2], rgb, RIM), triangle(out, e[0], e[2], e[3], rgb, RIM);
    }
    if (to - from > 6.28f) return;
    for (float a : {from, to}) {  // a cone's two sides
        const float sx = std::cos(a) * rim * 0.5f, sz = -std::sin(a) * rim * 0.5f;
        float p[4][3];
        at(0, a, p[0]), at(range, a, p[1]);
        for (int i = 0; i < 2; i++) {
            float* q = p[2 + i];
            const float* base = p[i];
            q[0] = base[0] + sx, q[1] = base[1], q[2] = base[2] + sz;
        }
        p[0][0] -= sx, p[0][2] -= sz, p[1][0] -= sx, p[1][2] -= sz;
        triangle(out, p[0], p[1], p[3], rgb, RIM), triangle(out, p[0], p[3], p[2], rgb, RIM);
    }
}

// A thrown thing's path: a ribbon turned to the eye, from 'start' with speed 'v' for 't' seconds; a ring where it ends.
void arc(std::vector<VeilVertex>& out, const float start[3], const float v[3], float t, const float eye[3], const float rgb[3]) {
    constexpr float G = 9.81f, HALF = 0.035f;
    const int n = std::clamp(int(t * 30), 4, 120);
    auto at = [&](float s, float* p) { p[0] = start[0] + v[0] * s, p[1] = start[1] + v[1] * s - 0.5f * G * s * s, p[2] = start[2] + v[2] * s; };
    float prev[2][3];
    for (int k = 0; k <= n; k++) {
        const float s = t * float(k) / float(n);
        float p[3], d[3] = {v[0], v[1] - G * s, v[2]}, to_eye[3];
        at(s, p);
        for (int i = 0; i < 3; i++) to_eye[i] = eye[i] - p[i];
        float side[3] = {d[1] * to_eye[2] - d[2] * to_eye[1], d[2] * to_eye[0] - d[0] * to_eye[2], d[0] * to_eye[1] - d[1] * to_eye[0]};
        const float len = std::sqrt(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]);
        float edge[2][3];
        for (int i = 0; i < 3; i++) {
            const float o = len > 1e-6f ? side[i] / len * HALF : 0;
            edge[0][i] = p[i] - o, edge[1][i] = p[i] + o;
        }
        if (k > 0) triangle(out, prev[0], prev[1], edge[1], rgb, RIM), triangle(out, prev[0], edge[1], edge[0], rgb, RIM);
        std::copy(&edge[0][0], &edge[0][0] + 6, &prev[0][0]);
    }
    float end[3];
    at(t, end);
    wedge(out, end[0], end[2], 0.4f, -3.14159265f, 3.14159265f, rgb, [&](float, float) { return end[1] + LIFT; });
}

// Around who has the behavior of steep{}: where the ground is too steep, an arrow up the slope with a red cross on it
// (owner, 16/12/2026, as in Death Stranding). On a fixed grid of the world, a little shuffled; they fade far from him.
void steep_marks(const World& m, std::vector<VeilVertex>& out) {
    auto far_of = m.tuning.find(m.steep.marks);
    if (far_of == m.tuning.end() || !m.terrain.enabled) return;
    const double reach = far_of->second.number;
    constexpr double EVERY = 1.6;
    constexpr float GREY[3] = {0.92f, 0.94f, 0.9f}, RED[3] = {1.0f, 0.12f, 0.08f};
    for (const Object& o : m.state.objects) {
        if (o.behavior != m.steep.behavior || reach <= 0) continue;
        const Vector3 p = m.physics.position(o.body);
        for (double gx = std::floor((p.x - reach) / EVERY); gx <= (p.x + reach) / EVERY; gx++)
            for (double gz = std::floor((p.z - reach) / EVERY); gz <= (p.z + reach) / EVERY; gz++) {
                const double mix = std::fabs(std::sin(gx * 12.9898 + gz * 78.233) * 43758.5453), a = mix - std::floor(mix), b = mix * 7 - std::floor(mix * 7);
                const double x = (gx + 0.2 + 0.6 * a) * EVERY, z = (gz + 0.2 + 0.6 * b) * EVERY, away = std::hypot(x - p.x, z - p.z);
                double ux, uz;
                if (away >= reach || !too_steep(m, x, z, ux, uz)) continue;
                const double y = terrain_height(m.terrain, x, z);
                if (std::fabs(y - p.y) > reach) continue;
                const double rise = (terrain_height(m.terrain, x + ux * 0.3, z + uz * 0.3) - terrain_height(m.terrain, x - ux * 0.3, z - uz * 0.3)) / 0.6;
                const double len = std::sqrt(1 + rise * rise), up[3] = {ux / len, rise / len, uz / len}, side[3] = {uz, 0, -ux};
                const double out_of[3] = {-ux * rise / len, 1 / len, -uz * rise / len};  // off the ground
                auto at = [&](double s, double u, double lift, float* q) {
                    const double c[3] = {x, y, z};
                    for (int i = 0; i < 3; i++) q[i] = float(c[i] + side[i] * s + up[i] * u + out_of[i] * lift);
                };
                const float alpha = float(std::min(1.0, 2 * (1 - away / reach)));
                auto bar = [&](double s0, double u0, double s1, double u1, double half, double lift, const float rgb[3]) {
                    const double l = std::hypot(s1 - s0, u1 - u0), nx = -(u1 - u0) / l * half, ny = (s1 - s0) / l * half;
                    float q[4][3];
                    at(s0 - nx, u0 - ny, lift, q[0]), at(s1 - nx, u1 - ny, lift, q[1]), at(s1 + nx, u1 + ny, lift, q[2]), at(s0 + nx, u0 + ny, lift, q[3]);
                    triangle(out, q[0], q[1], q[2], rgb, alpha * 0.9f), triangle(out, q[0], q[2], q[3], rgb, alpha * 0.9f);
                };
                bar(0, -0.3, 0, 0.28, 0.022, 0.06, GREY);
                bar(-0.13, 0.15, 0, 0.3, 0.022, 0.06, GREY), bar(0.13, 0.15, 0, 0.3, 0.022, 0.06, GREY);
                bar(-0.12, -0.15, 0.12, 0.09, 0.028, 0.08, RED), bar(-0.12, 0.09, 0.12, -0.15, 0.028, 0.08, RED);
            }
    }
}

}  // namespace

void add_gizmos(const World& m, const float eye[3], std::vector<VeilVertex>& out) {
    steep_marks(m, out);
    for (const Gizmo& g : m.gizmos) {
        if (!g.on.empty() && !switch_is_on(m, g.on)) continue;
        const float rgb[3] = {g.color[0], g.color[1], g.color[2]};
        for (const Object& o : m.state.objects) {
            if (o.behavior != g.behavior) continue;
            const float range = float(number(o, g.range, 0));
            if (range <= 0) continue;
            Vector3 p = m.physics.position(o.body);
            if (g.shape == "arc") {
                const float start[3] = {float(number(o, g.x, p.x)), float(number(o, g.y, p.y)), float(number(o, g.z, p.z))};
                const float v[3] = {float(number(o, g.vx, 0)), float(number(o, g.vy, 0)), float(number(o, g.vz, 0))};
                arc(out, start, v, range, eye, rgb);
                continue;
            }
            const bool own = !g.x.empty();  // its own center: follows the ground there, not the object's feet
            if (own) p.x = number(o, g.x, p.x), p.z = number(o, g.z, p.z);
            const float feet = float(p.y - o.half_height) + LIFT;
            auto height = [&](float x, float z) {
                if (!m.terrain.enabled) return feet;  // on the ground there; never under the feet (a floor indoors)
                const float ground = float(terrain_height(m.terrain, x, z)) + LIFT;
                return own ? ground : std::max(feet, ground);
            };
            float from = -3.14159265f, to = 3.14159265f;  // circle: all around
            if (g.shape == "cone") {
                const float facing = float(number(o, g.facing, 0)), half = float(number(o, g.angle, 0)) * 3.14159265f / 180;
                from = facing - half, to = facing + half;
            }
            wedge(out, float(p.x), float(p.z), range, from, to, rgb, height, g.shape != "ring");
        }
    }
}
