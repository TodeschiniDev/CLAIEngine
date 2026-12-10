#include "water.h"
#include "world.h"
#include <algorithm>
#include <cmath>

double water_depth(const World& m, double x, double z) {
    return m.terrain.enabled ? std::max(0.0, SEA_LEVEL - terrain_height(m.terrain, x, z)) : 0;
}

void wade(World& m) {
    if (!m.terrain.enabled) return;
    constexpr double AHEAD = 0.6;  // meters looked ahead, past the capsule's edge
    for (const Object& o : m.state.objects) {
        if (o.shape != ShapeKind::capsule || !o.movable) continue;
        const Vector3 p = m.physics.position(o.body), v = m.physics.velocity(o.body);
        const double speed = std::hypot(v.x, v.z);
        if (speed < 1e-6) continue;
        const double reach = o.radius + AHEAD, ax = p.x + v.x / speed * reach, az = p.z + v.z / speed * reach;
        const double limit = o.half_height;  // feet to waist
        if (water_depth(m, ax, az) <= limit || water_depth(m, ax, az) <= water_depth(m, p.x, p.z)) continue;
        // Downhill on the sea floor there (deeper water): take away the motion that way, keep the rest.
        const double gx = terrain_height(m.terrain, ax + 0.5, az) - terrain_height(m.terrain, ax - 0.5, az);
        const double gz = terrain_height(m.terrain, ax, az + 0.5) - terrain_height(m.terrain, ax, az - 0.5);
        const double gl = std::hypot(gx, gz);
        double nx = -v.x / speed, nz = -v.z / speed;  // flat floor: straight back
        if (gl > 1e-9) nx = gx / gl, nz = gz / gl;      // uphill = back toward the shore
        const double into = -(v.x * nx + v.z * nz);    // how fast it goes toward deeper water
        if (into > 0) m.physics.impulse(o.body, {nx * into, 0, nz * into});
    }
}
