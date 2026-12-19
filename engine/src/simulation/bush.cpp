#include "bush.h"
#include "detmath.h"
#include "world.h"
#include <algorithm>
#include <cmath>

double bush_between(const World& w, Vector3 a, Vector3 b) {
    const double dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z, length = std::sqrt(dx * dx + dy * dy + dz * dz);
    double sum = 0;
    for (const Object& o : w.state.objects) {
        if (o.body >= w.glass_body.size() || w.glass_body[o.body] != 2) continue;
        // In the box's own axes: from where to where of the way (0 to 1) is inside.
        const double c = mat::cos(o.yaw), s = mat::sin(o.yaw), ax = a.x - o.origin.x, az = a.z - o.origin.z;
        const double from[3] = {c * ax - s * az, a.y - o.origin.y, s * ax + c * az}, way[3] = {c * dx - s * dz, dy, s * dx + c * dz};
        const double half[3] = {o.half_x > 0 ? o.half_x : o.half_height, o.half_height, o.half_z > 0 ? o.half_z : o.half_height};
        double in = 0, out = 1;
        for (int i = 0; i < 3; i++) {
            if (std::fabs(way[i]) < 1e-9) {
                if (std::fabs(from[i]) > half[i]) out = -1;
                continue;
            }
            const double one = (-half[i] - from[i]) / way[i], two = (half[i] - from[i]) / way[i];
            in = std::max(in, std::min(one, two)), out = std::min(out, std::max(one, two));
        }
        if (out > in) sum += (out - in) * length;
    }
    return sum;
}
