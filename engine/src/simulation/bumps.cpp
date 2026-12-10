#include "bumps.h"
#include "world.h"
#include <algorithm>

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
