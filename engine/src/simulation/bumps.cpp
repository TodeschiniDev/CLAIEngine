#include "bumps.h"
#include "terrain.h"
#include "world.h"
#include <algorithm>
#include <cmath>

std::vector<std::pair<uint32_t, double>> rising_before(const World& m) {
    std::vector<std::pair<uint32_t, double>> r;
    for (const Object& o : m.state.objects)
        if (o.movable && o.shape == ShapeKind::capsule) r.push_back({o.body, m.physics.velocity(o.body).y});
    return r;
}

void calm_bumps(World& m, const std::vector<std::pair<uint32_t, double>>& before) {
    for (const auto& [body, vy] : before) {
        const double now = m.physics.velocity(body).y, most = std::max(vy, 0.0) + MAX_BUMP;
        if (now > most) m.physics.impulse(body, {0, most - now, 0});
    }
}

void keep_inside(World& m) {
    if (!m.terrain.enabled || !m.terrain.hills_edge) return;
    const double limit = 0.95 * m.terrain.size / 2;
    for (const Object& o : m.state.objects) {
        if (!o.movable || o.shape != ShapeKind::capsule) continue;
        const Vector3 p = m.physics.position(o.body);
        if (std::fabs(p.x) <= limit && std::fabs(p.z) <= limit) continue;
        const double x = std::clamp(p.x, -limit, limit), z = std::clamp(p.z, -limit, limit);
        m.physics.place(o.body, {x, std::max(p.y, terrain_height(m.terrain, x, z) + o.half_height), z});
    }
}

void catch_fallen(World& m) {
    if (!m.terrain.enabled) return;
    for (const Object& o : m.state.objects) {
        if (!o.movable || o.shape != ShapeKind::capsule) continue;
        const Vector3 p = m.physics.position(o.body);
        const double ground = terrain_height(m.terrain, p.x, p.z);
        if (p.y < ground - FELL_BELOW) m.physics.place(o.body, {p.x, ground + o.half_height + 0.3, p.z});
    }
}
