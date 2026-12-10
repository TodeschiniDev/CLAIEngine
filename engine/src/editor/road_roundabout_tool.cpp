// Balão mode of the road tool: the junction nearest the mouse lights up with the ring it would get (its two
// edges, in cyan); a click there makes it (road_roundabout); Esc or the panel's button leaves the mode.
#include "editor.h"
#include "terrain.h"
#include <cmath>
#include <cstdio>

namespace {

constexpr uint32_t RING = 0xffffdc3c;  // light blue (0xAABBGGRR)
constexpr float CATCH_PX = 60;         // a junction this close to the mouse on the screen is the one

}  // namespace

bool Editor::roundabout_input(const World& w, const Controls& c, const View& view, int width, int height, std::vector<std::string>& out) {
    if (!roundabout) return false;
    road_drag = road_hover = 0, road_near = false;
    if (c.toggle_pause) {
        roundabout = false, message = "balão cancelado";
        return true;
    }
    const RoadNetwork* n = w.terrain.roads.get();
    const RoadJunction* best = nullptr;
    float best_px = CATCH_PX;
    for (size_t i = 0; n && !c.mouse_away && i < n->junctions.size(); i++) {
        const RoadJunction& j = n->junctions[i];
        const float p[3] = {float(j.x), float(j.y), float(j.z)};
        if (float sx, sy; view.to_screen(p, width, height, sx, sy) && std::hypot(sx - c.mouse_x, sy - c.mouse_y) < best_px)
            best = &j, best_px = std::hypot(sx - c.mouse_x, sy - c.mouse_y);
    }
    if (!best) {
        if (c.mouse_left_down && !c.mouse_away) message = "balão: clique perto de um cruzamento (Esc cancela)";
        return true;
    }
    double half = 0;  // the ring is as wide as the widest road there
    for (const auto& [road, sample] : best->on) half = std::max(half, n->roads[road].half);
    for (const double r : {roundabout_radius - half, roundabout_radius + half})
        for (int k = 0; k < 48; k++) {
            const double a = k * 0.1309, b = (k + 1) * 0.1309;
            float p[3] = {float(best->x + std::cos(a) * r), 0, float(best->z + std::sin(a) * r)}, q[3] = {float(best->x + std::cos(b) * r), 0, float(best->z + std::sin(b) * r)};
            p[1] = float(terrain_height(w.terrain, p[0], p[2])) + 0.3f, q[1] = float(terrain_height(w.terrain, q[0], q[2])) + 0.3f;
            if (float x0, y0, x1, y1; view.to_screen(p, width, height, x0, y0) && view.to_screen(q, width, height, x1, y1))
                gizmo_lines.push_back({x0, y0, x1, y1, RING, 2.5f});
        }
    if (c.mouse_left_down) {
        char b[96];
        std::snprintf(b, sizeof b, "road_roundabout %.2f %.2f %.1f", best->x, best->z, roundabout_radius);
        out.push_back(b), roundabout = false;
    }
    return true;
}
