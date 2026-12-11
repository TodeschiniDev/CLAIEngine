// What the mouse ray points at: a placed piece (pick) or a character (pick_character, for Ctrl+click).
#include "editor.h"
#include <algorithm>

std::string Editor::pick(const World& w, const float from[3], const float dir[3]) const {
    std::string best;
    float nearest = 1e9f;
    for (const Placement& p : edits.placed()) {  // each as a ball around its box
        const float c[3] = {float(p.x), float(p.y + p.box[1]), float(p.z)};
        const float r = float(std::max({p.box[0], p.box[1], p.box[2]})) * 1.3f;
        const float to[3] = {c[0] - from[0], c[1] - from[1], c[2] - from[2]};
        const float along = to[0] * dir[0] + to[1] * dir[1] + to[2] * dir[2];
        const float away2 = to[0] * to[0] + to[1] * to[1] + to[2] * to[2] - along * along;
        if (along > 0 && away2 < r * r && along < nearest) nearest = along, best = p.name;
    }
    (void)w;
    return best;
}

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
