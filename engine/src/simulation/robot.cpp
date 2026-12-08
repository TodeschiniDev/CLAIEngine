#include "robot.h"
#include "world.h"
#include <cmath>
#include <cstdio>

std::string robot_command(World& m) {
    RobotState& r = m.state.robot;
    const RobotConfig& c = m.robot;
    if (!c.defined || !r.active || r.done) return "";
    Object* o = find_object(m, c.object);
    if (!o) return "";
    const Vector3 p = m.physics.position(o->body);
    // Arrived at the current point: next one (or done).
    while (r.next < c.route.size()) {
        const double dx = c.route[r.next].first - p.x, dz = c.route[r.next].second - p.z;
        if (dx * dx + dz * dz > c.reach * c.reach) break;
        r.next++;
    }
    if (r.next >= c.route.size()) {
        r.done = true;
        m.events.add(m.state.step, "robo chegou ao fim do roteiro");
        return "move 0 0";
    }
    // Progress check every 2 s: stuck (less than 1 m) -> jump and walk sideways for 1 s.
    if (m.state.step >= r.check_step + 120) {
        const double moved = std::sqrt((p.x - r.check_x) * (p.x - r.check_x) + (p.z - r.check_z) * (p.z - r.check_z));
        if (r.check_step > 0 && moved < 1) {
            r.sidestep = 60;
            m.events.add(m.state.step, "robo preso: pula e desvia");
            r.check_step = m.state.step, r.check_x = p.x, r.check_z = p.z;
            return "jump";
        }
        r.check_step = m.state.step, r.check_x = p.x, r.check_z = p.z;
    }
    double dx = c.route[r.next].first - p.x, dz = c.route[r.next].second - p.z;
    const double n = std::sqrt(dx * dx + dz * dz);
    dx /= n, dz /= n;
    if (r.sidestep > 0) {  // a quarter turn to the right, a bit forward
        r.sidestep--;
        const double sx = -dz, sz = dx;
        dx = sx * 0.9 + dx * 0.4, dz = sz * 0.9 + dz * 0.4;
        const double k = std::sqrt(dx * dx + dz * dz);
        dx /= k, dz /= k;
    }
    char b[48];
    std::snprintf(b, sizeof b, "move %.3f %.3f", dx + 0.0, dz + 0.0);  // + 0 removes "-0"
    return b;
}
