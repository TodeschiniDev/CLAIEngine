// The owner's test shapes (gizmo{}): a soldier's sight cone, a noise circle... as glowing dots on the ground,
// while their test switch is on. Picture only.
#include "scene.h"
#include <algorithm>
#include <cmath>

namespace {

double number(const Object& o, const std::string& name, double fallback) {
    auto it = o.values.find(name);
    return it == o.values.end() || it->second.text ? fallback : it->second.number;
}

}  // namespace

void add_gizmos(const World& m, const SceneMeshes& meshes, std::vector<DrawItem>& scene) {
    constexpr float GAP = 0.45f, DOT = 0.045f;  // meters between dots, dot size
    const float upright[4] = {0, 0, 0, 1};
    for (const Gizmo& g : m.gizmos) {
        if (!g.on.empty() && !switch_is_on(m, g.on)) continue;
        for (const Object& o : m.state.objects) {
            if (o.behavior != g.behavior) continue;
            const float range = float(number(o, g.range, 0));
            if (range <= 0) continue;
            Vector3 p = m.physics.position(o.body);
            const bool own = !g.x.empty();  // its own center: follows the ground there, not the object's feet
            if (own) p.x = number(o, g.x, p.x), p.z = number(o, g.z, p.z);
            const float feet = float(p.y - o.half_height) + 0.08f;
            auto dot = [&](float x, float z) {
                const float y = own && m.terrain.enabled ? float(terrain_height(m.terrain, x, z)) + 0.08f : feet;
                DrawItem d;
                d.mesh = meshes.sphere;
                const float at[3] = {x, y, z};
                d.model = Mat4::object(at, upright, DOT);
                for (int i = 0; i < 3; i++) d.color[i] = g.color[size_t(i)];
                d.glow = 1;
                scene.push_back(d);
            };
            float from = -3.14159265f, to = 3.14159265f;  // circle: all around
            if (g.shape == "cone") {
                const float facing = float(number(o, g.facing, 0)), half = float(number(o, g.angle, 0)) * 3.14159265f / 180;
                from = facing - half, to = facing + half;
                for (float r = GAP; r < range; r += GAP)  // the two edges
                    for (float a : {from, to}) dot(float(p.x) + r * std::sin(a), float(p.z) + r * std::cos(a));
            }
            const int arc = std::max(4, int((to - from) * range / GAP));
            for (int k = 0; k <= arc; k++) {
                const float a = from + (to - from) * float(k) / float(arc);
                dot(float(p.x) + range * std::sin(a), float(p.z) + range * std::cos(a));
            }
        }
    }
}
