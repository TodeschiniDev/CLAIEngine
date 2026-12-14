// The character the mouse ray points at (Ctrl+click). Placed pieces: pick, in placing.cpp.
#include "editor.h"
#include <algorithm>

std::string Editor::pick_character(const World& w, const float from[3], const float dir[3], float& along) const {
    std::string best;
    for (const Object& o : w.state.objects) {
        if (o.behavior.empty() || o.shape != ShapeKind::capsule) continue;
        const Vector3 p = w.physics.position(o.body);
        const float to[3] = {float(p.x) - from[0], float(p.y) - from[1], float(p.z) - from[2]};
        const float a = to[0] * dir[0] + to[1] * dir[1] + to[2] * dir[2];
        const float away2 = to[0] * to[0] + to[1] * to[1] + to[2] * to[2] - a * a;
        const float r = float(o.half_height);
        if (a > 0 && away2 < r * r && a < along) along = a, best = o.name;
    }
    return best;
}
