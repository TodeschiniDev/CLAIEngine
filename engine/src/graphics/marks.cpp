// Bullet holes (game.mark): a dark spot in a ring of chipped material, flat on the face it hit, and for a moment a few
// sparks flying off. Picture only.
#include "scene.h"
#include <algorithm>
#include <cmath>
#include <map>

void add_marks(const World& m, const SceneMeshes& meshes, std::vector<DrawItem>& scene) {
    if (m.marks.empty()) return;
    std::map<std::string, const Object*> pieces;
    for (const Mark& k : m.marks) pieces[k.object] = nullptr;
    for (const Object& o : m.state.objects)
        if (auto it = pieces.find(o.name); it != pieces.end()) it->second = &o;
    for (const Mark& k : m.marks) {
        if (k.born > m.state.step) continue;
        const Object* o = pieces[k.object];
        if (!k.object.empty() && (!o || o->archetype != k.archetype)) continue;
        // The face's own directions: n out of it, u and v along it.
        const float* n = k.normal;
        const bool flat = std::fabs(n[1]) > 0.9f;
        float u[3] = {flat ? 1 - n[0] * n[0] : n[2], flat ? -n[0] * n[1] : 0, flat ? -n[0] * n[2] : -n[0]};
        const float l = std::max(1e-4f, std::sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]));
        for (float& x : u) x /= l;
        const float v[3] = {n[1] * u[2] - n[2] * u[1], n[2] * u[0] - n[0] * u[2], n[0] * u[1] - n[1] * u[0]};
        const float at[3] = {float(k.at.x), float(k.at.y), float(k.at.z)};
        auto shape = [&](int mesh, const float p[3], const float x[3], const float y[3], const float z[3], float shade, float glow) {
            DrawItem d;
            d.mesh = mesh, d.shadow = false, d.glow = glow;
            for (int i = 0; i < 3; i++) d.model.m[i] = x[i], d.model.m[4 + i] = y[i], d.model.m[8 + i] = z[i], d.model.m[12 + i] = p[i];
            d.model.m[3] = d.model.m[7] = d.model.m[11] = 0, d.model.m[15] = 1;
            d.color[0] = shade, d.color[1] = shade * (glow > 0 ? 0.75f : 0.97f), d.color[2] = shade * (glow > 0 ? 0.4f : 0.92f);
            scene.push_back(d);
        };
        auto spot = [&](float size, float thick, float shade) {
            float x[3], y[3], z[3];
            for (int i = 0; i < 3; i++) x[i] = u[i] * size, y[i] = n[i] * thick, z[i] = v[i] * size;
            shape(meshes.sphere, at, x, y, z, shade, 0);
        };
        const float wide = 0.028f + 0.008f * float(k.born % 3);
        spot(wide, 0.002f, 0.42f), spot(wide * 0.45f, 0.004f, 0.03f);
        const float age = float(m.state.step - k.born) / 60;
        if (age > 0.16f) continue;
        for (int i = 0; i < 6; i++) {  // sparks: out of the face, spread around it
            const float turn = float(i) * 1.047f + float(k.born % 7), open = 0.5f + 0.4f * float((i * 5 + int(k.born)) % 4) / 3;
            float way[3], p[3], x[3], y[3], z[3];
            for (int c = 0; c < 3; c++) way[c] = n[c] * (1.1f - open) + (u[c] * std::cos(turn) + v[c] * std::sin(turn)) * open;
            const float out = 0.05f + age * 3.5f, length = 0.05f * (1 - age / 0.16f) + 0.005f;
            for (int c = 0; c < 3; c++) p[c] = at[c] + way[c] * out, z[c] = way[c] * length;
            const float w = std::max(1e-4f, std::hypot(way[0], way[2])), thin = 0.004f;
            x[0] = way[2] / w * thin, x[1] = 0, x[2] = -way[0] / w * thin;
            y[0] = 0, y[1] = thin, y[2] = 0;
            shape(meshes.cube, p, x, y, z, 1, 1);
        }
    }
}
