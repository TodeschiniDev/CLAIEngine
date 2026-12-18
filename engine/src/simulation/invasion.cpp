// The start of an invasion and the base's border (invasion.h).
#include "invasion.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>

void start_invasion(World& w, int n) {
    if (!w.base.on || n < 1 || n > int(w.base.entries.size())) {
        w.events.add(w.state.step, "invasao: a base nao tem a entrada " + std::to_string(n));
        return;
    }
    const std::string who = !w.camera.follow.empty() ? w.camera.follow : !w.terrain.focus.empty() ? w.terrain.focus : "player";
    Object* p = find_object(w, who);
    if (!p) return;
    const FencePoint& at = w.base.entries[size_t(n - 1)];
    const double ground = w.terrain.enabled ? terrain_height(w.terrain, at.x, at.z) : 0;
    w.physics.place(p->body, {at.x, ground + p->half_height + 0.1, at.z});
    w.state.invading = n;
    w.state.switches.clear();
    w.events.add(w.state.step, "invasao pela entrada " + std::to_string(n));
}

double border_left(const BaseLot& b, double x, double z) {
    const auto& p = b.border;
    if (p.size() < 3) return -1;
    bool inside = false;
    double near = 1e18;
    for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) {
        const FencePoint &a = p[i], &c = p[j];
        if ((a.z > z) != (c.z > z) && x < (c.x - a.x) * (z - a.z) / (c.z - a.z) + a.x) inside = !inside;
        const double dx = c.x - a.x, dz = c.z - a.z, len = dx * dx + dz * dz;
        const double t = len > 0 ? std::clamp(((x - a.x) * dx + (z - a.z) * dz) / len, 0.0, 1.0) : 0;
        near = std::min(near, std::hypot(x - a.x - t * dx, z - a.z - t * dz));
    }
    return inside ? near : 0;
}
