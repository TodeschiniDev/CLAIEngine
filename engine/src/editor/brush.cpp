// The terrain brush of the editor: a stroke under the mouse becomes "sculpt" commands (one undo).
#include "editor.h"
#include "terrain.h"
#include <algorithm>
#include <cstdio>

void Editor::brush_input(const World& w, const Controls& c, float dt, const float from[3], const float dir[3],
                         std::vector<std::string>& out) {
    brush_hit = brush != none && w.terrain.enabled && ground_hit(w, from, dir, brush_at);
    if (!c.mouse_left || !brush_hit) {
        painting = false;
        return;
    }
    const bool first = !painting;
    if (first) painting = true, paint_level = brush_at[1], paint_wait = 0;
    paint_wait -= dt;
    if (!first && paint_wait > 0) return;
    const float every = 0.08f;  // a dab now and then (not every frame): each one is a command
    paint_wait = every;
    static const char* const MODE[] = {"", "raise", "lower", "smooth", "flatten", "clear", "grow"};
    const bool shape = brush == smooth || brush == flatten;
    const float amount = shape ? std::clamp(brush_strength * every * 4, 0.0f, 1.0f) : brush_strength * every;
    char b[160];
    std::snprintf(b, sizeof b, "%s %s %.2f %.2f %.2f %.3f %.2f", first ? "sculpt" : "sculpt+", MODE[brush], brush_at[0], brush_at[2],
                  brush_radius, amount, paint_level);
    out.push_back(b);
}
