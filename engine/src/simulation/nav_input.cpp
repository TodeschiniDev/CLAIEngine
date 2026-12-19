// What the map of paths is made from (navigation{}): the world as the physics has it, inside the map's square.
// The ground of the terrain (same spacing as its physics), the sidewalks, the still objects (their boxes turned
// like the bodies, or their exact triangles). Deterministic: own sine and cosine, fixed order.
#include "collision_mesh.h"
#include "stairs.h"
#include "detmath.h"
#include "gates.h"
#include "road_walk.h"
#include "world.h"
#include <algorithm>

namespace {

struct Soup {
    std::vector<float>& v;
    std::vector<int>& t;
    void point(double x, double y, double z) { v.push_back(float(x)), v.push_back(float(y)), v.push_back(float(z)); }
    // A box: center (in the body), half sides, then the body's place and turn about the vertical.
    void box(double cx, double cy, double cz, double hx, double hy, double hz, const Vector3& at, double c, double s) {
        const int base = int(v.size() / 3);
        for (int i = 0; i < 8; i++) {
            const double x = cx + ((i & 1) ? hx : -hx), y = cy + ((i & 2) ? hy : -hy), z = cz + ((i & 4) ? hz : -hz);
            point(at.x + c * x + s * z, at.y + y, at.z - s * x + c * z);
        }
        static const int faces[12][3] = {{2, 6, 7}, {2, 7, 3}, {0, 1, 5}, {0, 5, 4}, {0, 2, 3}, {0, 3, 1},
                                         {4, 5, 7}, {4, 7, 6}, {0, 4, 6}, {0, 6, 2}, {1, 3, 7}, {1, 7, 5}};
        for (const auto& f : faces)
            for (int k : f) t.push_back(base + k);
    }
};

}  // namespace

void navigation_input(const World& m, const NavConfig& cfg, std::vector<float>& v, std::vector<int>& t) {
    Soup soup{v, t};
    const double x0 = cfg.x - cfg.size, z0 = cfg.z - cfg.size, x1 = cfg.x + cfg.size, z1 = cfg.z + cfg.size;
    auto inside = [&](const Vector3& p, double reach) { return p.x + reach >= x0 && p.x - reach <= x1 && p.z + reach >= z0 && p.z - reach <= z1; };
    if (m.terrain.enabled) {  // the ground: a grid as fine as the physics' heights
        const double step = m.terrain.chunk / (m.terrain.samples - 1);
        const int n = int(2 * cfg.size / step) + 2;
        const int base = int(v.size() / 3);
        for (int j = 0; j < n; j++)
            for (int i = 0; i < n; i++) {
                const double x = x0 + i * step, z = z0 + j * step;
                soup.point(x, terrain_height(m.terrain, x, z), z);
            }
        for (int j = 0; j + 1 < n; j++)
            for (int i = 0; i + 1 < n; i++) {
                const int a = base + j * n + i, b = a + 1, d = a + n, e = d + 1;
                t.insert(t.end(), {a, d, b, b, d, e});
            }
        if (m.terrain.roads) {  // the sidewalks (9 numbers per triangle, world coordinates)
            const std::vector<float> walk = walk_in(*m.terrain.roads, x0, z0, 2 * cfg.size);
            for (size_t k = 0; k + 8 < walk.size(); k += 9) {
                const int b = int(v.size() / 3);
                v.insert(v.end(), walk.begin() + long(k), walk.begin() + long(k + 9));
                t.insert(t.end(), {b, b + 1, b + 2});
            }
        }
    }
    for (const Object& o : m.state.objects) {
        if (o.movable || o.archetype == GATE_LEAF) continue;  // a gate shuts its own part (gate_zones)
        const double c = mat::cos(o.yaw), s = mat::sin(o.yaw);
        auto col = m.collisions.find(o.archetype);
        auto arch = m.archetypes.find(o.archetype);
        if (arch != m.archetypes.end() && arch->second.bush) continue;  // tall grass: walked through
        if (o.shape == ShapeKind::mesh && col != m.collisions.end() && col->second && arch != m.archetypes.end()) {
            if (!inside(o.origin, 20)) continue;
            const double k = arch->second.scale;
            const std::vector<float>& b = col->second->boxes;
            for (size_t i = 0; i + 5 < b.size(); i += 6)  // as create_body: the pivot at the base, the body at the middle
                soup.box(b[i] * k, b[i + 1] * k - o.half_height, b[i + 2] * k, b[i + 3] * k, b[i + 4] * k, b[i + 5] * k, o.origin, c, s);
            if (b.empty()) {
                const std::vector<float>& p = col->second->points;
                const int base = int(v.size() / 3);
                for (size_t i = 0; i + 2 < p.size(); i += 3) {
                    const double x = p[i] * k, y = p[i + 1] * k - o.half_height, z = p[i + 2] * k;
                    soup.point(o.origin.x + c * x + s * z, o.origin.y + y, o.origin.z - s * x + c * z);
                }
                for (uint32_t q : col->second->triangles) t.push_back(base + int(q));
            }
            continue;
        }
        if (o.shape == ShapeKind::box && arch != m.archetypes.end() && arch->second.stairs) {
            std::vector<float> p;
            std::vector<uint32_t> faces;
            stair_ramp({o.half_x, o.half_height, o.half_z, arch->second.stairs_under}, p, faces);
            const int base = int(v.size() / 3);
            for (size_t i = 0; i + 2 < p.size(); i += 3)
                soup.point(o.origin.x + c * p[i] + s * p[i + 2], o.origin.y + p[i + 1], o.origin.z - s * p[i] + c * p[i + 2]);
            for (uint32_t q : faces) t.push_back(base + int(q));
            continue;
        }
        const double hx = o.half_x > 0 ? o.half_x : o.half_height, hz = o.half_z > 0 ? o.half_z : o.half_height;
        if (o.shape == ShapeKind::box || o.shape == ShapeKind::mesh || o.shape == ShapeKind::sphere)
            if (inside(o.origin, std::max(hx, hz)) || !m.terrain.enabled) soup.box(0, 0, 0, hx, o.half_height, hz, o.origin, c, s);
    }
}
