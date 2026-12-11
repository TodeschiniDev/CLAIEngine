// The editor's patrol tool: every route as a loop of lines on top of everything (the soldier walks it round and
// round), its points as squares (the first one, where the soldier starts, with a circle), the seconds it waits
// written beside a point. Picked in screen pixels, like the road tool.
#include "editor.h"
#include "terrain.h"
#include <cmath>
#include <cstdio>

namespace {

constexpr uint32_t rgba(int r, int g, int b, int a = 255) { return uint32_t(a) << 24 | uint32_t(b) << 16 | uint32_t(g) << 8 | uint32_t(r); }
const uint32_t ROUTE = rgba(230, 60, 60), CHOSEN_ROUTE = rgba(255, 120, 90), POINT = rgba(255, 140, 30), CHOSEN = rgba(255, 215, 40);
const uint32_t DARK = rgba(15, 15, 15, 170);
constexpr float PICK = 12;  // pixels

std::string two(float a, float b) {
    char s[64];
    std::snprintf(s, sizeof s, "%.2f %.2f", a, b);
    return s;
}

}  // namespace

void Editor::patrol_input(const World& w, const Controls& c, const View& view, int width, int height, std::vector<std::string>& out) {
    if (!patrol_tool) {
        patrol_drag = 0, patrol_hover = -1;
        return;
    }
    auto at = [&](double x, double z, float& sx, float& sy) {
        const float p[3] = {float(x), float(w.terrain.enabled ? terrain_height(w.terrain, x, z) : 0) + 0.3f, float(z)};
        return view.to_screen(p, width, height, sx, sy);
    };
    auto line = [&](float x0, float y0, float x1, float y1, uint32_t color, float thick) {
        gizmo_lines.push_back({x0, y0, x1, y1, DARK, thick + 2});
        gizmo_lines.push_back({x0, y0, x1, y1, color, thick});
    };
    float from[3], dir[3], hit_at[3];
    view.ray(c.mouse_x, c.mouse_y, width, height, from, dir);
    const bool hit = ground_hit(w, from, dir, hit_at);
    const Patrol* r = edits.patrol(patrol);
    if (c.toggle_pause && r) patrol.clear(), patrol_point = -1, r = nullptr, message = "nenhuma patrulha escolhida: o próximo clique começa outra (outro soldado)";
    if (r && (patrol_point < 0 || patrol_point >= int(r->points.size()))) patrol_point = int(r->points.size()) - 1;
    if (c.erase && r && c.fast) out.push_back("patrol_delete " + patrol);
    else if (c.erase && r) out.push_back("patrol_erase " + patrol + " " + std::to_string(patrol_point));
    const bool away = c.mouse_away && !patrol_drag;
    if (!patrol_drag) {  // the point under the mouse
        patrol_hover = -1;
        float best = PICK;
        if (!away)
            for (const Patrol& p : edits.patrols())
                for (size_t i = 0; i < p.points.size(); i++) {
                    float sx, sy;
                    if (!at(p.points[i].x, p.points[i].z, sx, sy)) continue;
                    if (const float d = std::hypot(sx - c.mouse_x, sy - c.mouse_y); d < best) best = d, patrol_hover = int(i), hover_patrol = p.name;
                }
    }
    if (right_click(c) && !away) {
        if (patrol_hover >= 0 && c.fast) out.push_back("patrol_delete " + hover_patrol);
        else if (patrol_hover >= 0) out.push_back("patrol_erase " + hover_patrol + " " + std::to_string(patrol_hover));
        else message = "clique direito em cima de um ponto o apaga; com Shift, a patrulha inteira";
    }
    if (c.mouse_left_down && !away) {
        press_x = c.mouse_x, press_y = c.mouse_y;
        if (patrol_hover >= 0) {  // a point: chosen (to drag); Ctrl+click opens its window
            patrol_drag = 1, patrol = hover_patrol, patrol_point = patrol_hover;
            if (c.ctrl) inspected = hover_patrol, inspected_point = patrol_hover;
        }
        else if (hit && r && patrol_point + 1 < int(r->points.size()))  // after the chosen point (not the last): in between
            out.push_back("patrol_insert " + patrol + " " + std::to_string(patrol_point + 1) + " " + two(hit_at[0], hit_at[2]));
        else if (hit && r) out.push_back("patrol_add " + patrol + " " + two(hit_at[0], hit_at[2]));
        else if (hit) out.push_back("patrol_new " + two(hit_at[0], hit_at[2]));
    }
    r = edits.patrol(patrol);
    const bool point_ok = r && patrol_point >= 0 && patrol_point < int(r->points.size());
    if (patrol_drag && !c.mouse_left) {  // let go: the point lands there
        const bool moved = std::fabs(c.mouse_x - press_x) + std::fabs(c.mouse_y - press_y) > 4;
        if (moved && hit && point_ok) out.push_back("patrol_move " + patrol + " " + std::to_string(patrol_point) + " " + two(hit_at[0], hit_at[2]));
        patrol_drag = 0;
    }
    for (const Patrol& p : edits.patrols()) {
        const bool mine = p.name == patrol;
        const size_t n = p.points.size();
        auto point_of = [&](size_t i, double& x, double& z) {  // the dragged point follows the mouse
            x = p.points[i].x, z = p.points[i].z;
            if (mine && patrol_drag && hit && int(i) == patrol_point) x = hit_at[0], z = hit_at[2];
        };
        for (size_t i = 0; i < n && n > 1; i++) {  // the loop: the last point goes back to the first
            double x0, z0, x1, z1;
            point_of(i, x0, z0), point_of((i + 1) % n, x1, z1);
            float a, b, cx, cy;
            if (at(x0, z0, a, b) && at(x1, z1, cx, cy)) line(a, b, cx, cy, mine ? CHOSEN_ROUTE : ROUTE, mine ? 3.0f : 2.0f);
        }
        for (size_t i = 0; i < n; i++) {
            double x, z;
            point_of(i, x, z);
            float sx, sy;
            if (!at(x, z, sx, sy)) continue;
            const bool chosen = mine && int(i) == patrol_point, lit = !patrol_drag && patrol_hover == int(i) && hover_patrol == p.name;
            const float s = chosen ? 7.0f : 5.0f;
            const uint32_t color = chosen || lit ? CHOSEN : POINT;
            line(sx - s, sy - s, sx + s, sy - s, color, 2), line(sx + s, sy - s, sx + s, sy + s, color, 2);
            line(sx + s, sy + s, sx - s, sy + s, color, 2), line(sx - s, sy + s, sx - s, sy - s, color, 2);
            if (i == 0)  // where the soldier starts
                for (int k = 0; k < 12; k++) {
                    const float u = float(k) * 0.5235988f, v = float(k + 1) * 0.5235988f;
                    line(sx + 12 * std::cos(u), sy + 12 * std::sin(u), sx + 12 * std::cos(v), sy + 12 * std::sin(v), color, 2);
                }
            if (p.points[i].wait > 0) {
                char b[32];
                std::snprintf(b, sizeof b, "%.0f s", p.points[i].wait);
                gizmo_labels.push_back({sx + 10, sy - 22, b});
            }
        }
    }
}
