// The character the mouse ray points at (Ctrl+click). Placed pieces: pick, in placing.cpp.
#include "editor.h"
#include <algorithm>

std::string Editor::pick_character(const World& w, const float from[3], const float dir[3], float& along) const {
    std::string best;
    for (const Object& o : w.state.objects) {
        if (o.behavior.empty() || o.shape != ShapeKind::capsule) continue;
        const Vector3 p = w.physics.position(o.body);
        float at[3] = {float(p.x), float(p.y), float(p.z)};
        if (drawn) drawn(o.name, at);  // the click is on what is seen
        const float to[3] = {at[0] - from[0], at[1] - from[1], at[2] - from[2]};
        const float a = to[0] * dir[0] + to[1] * dir[1] + to[2] * dir[2];
        const float away2 = to[0] * to[0] + to[1] * to[1] + to[2] * to[2] - a * a;
        const float r = float(o.half_height);
        if (a > 0 && away2 < r * r && a < along) along = a, best = o.name;
    }
    return best;
}

// Ctrl+click, with any tool: the character's window. The click is spent (it chooses, paints and places nothing),
// except on a point of a patrol, which is the patrol tool's.
void Editor::inspect_click(const World& w, Controls& c, const float from[3], const float dir[3]) {
    if (!c.ctrl || !c.mouse_left_down || (patrol_tool && patrol_hover >= 0)) return;
    float along = 1e9f;
    const std::string character = pick_character(w, from, dir, along);
    if (character.empty()) message = "Ctrl+clique: aponte para o jogador ou um soldado";
    else inspected = character, inspected_point = -1, selected.clear();
    c.mouse_left = c.mouse_left_down = false;
}
