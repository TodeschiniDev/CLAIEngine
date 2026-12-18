// The editor's Invasão tool: the base's entries (numbered circles: where an invader may start) and its border (a green
// loop: leaving it with the objective wins). Picked in screen pixels, like the patrol tool.
#include "editor.h"
#include "terrain.h"
#include <cmath>
#include <cstdio>

namespace {

constexpr uint32_t rgba(int r, int g, int b, int a = 255) { return uint32_t(a) << 24 | uint32_t(b) << 16 | uint32_t(g) << 8 | uint32_t(r); }
const uint32_t ENTRY = rgba(80, 170, 255), BORDER = rgba(70, 220, 110), CHOSEN = rgba(255, 215, 40), DARK = rgba(15, 15, 15, 170);
constexpr float PICK = 12;  // pixels

std::string two(float a, float b) {
    char s[64];
    std::snprintf(s, sizeof s, "%.2f %.2f", a, b);
    return s;
}

}  // namespace

void Editor::invade_input(const World& w, const Controls& c, const View& view, int width, int height, std::vector<std::string>& out) {
    if (!invade_tool || !edits.has_base()) {
        invade_drag = 0, invade_hover = -1;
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
    const std::vector<FencePoint>& points = invade_border ? edits.base().border : edits.base().entries;
    const std::string kind = invade_border ? "base_border_" : "base_entry_";
    if (invade_point >= int(points.size())) invade_point = int(points.size()) - 1;
    if (c.toggle_pause) invade_point = -1;
    const bool away = c.mouse_away && !invade_drag;
    if (!invade_drag) {
        invade_hover = -1;
        float best = PICK;
        for (size_t i = 0; i < points.size() && !away; i++) {
            float sx, sy;
            if (at(points[i].x, points[i].z, sx, sy))
                if (const float d = std::hypot(sx - c.mouse_x, sy - c.mouse_y); d < best) best = d, invade_hover = int(i);
        }
    }
    if (right_click(c) && !away) {
        if (invade_border && c.fast && !points.empty()) out.push_back("base_border_clear");
        else if (invade_hover >= 0) out.push_back(kind + "erase " + std::to_string(invade_hover));
        else message = "clique direito em cima de um ponto o apaga";
    }
    if (c.mouse_left_down && !away) {
        press_x = c.mouse_x, press_y = c.mouse_y;
        if (invade_hover >= 0) invade_drag = 1, invade_point = invade_hover;
        else if (hit && invade_border && invade_point >= 0) out.push_back("base_border_add " + two(hit_at[0], hit_at[2]) + " " + std::to_string(invade_point)), invade_point++;
        else if (hit) out.push_back(kind + "add " + two(hit_at[0], hit_at[2])), invade_point = int(points.size());
    }
    if (invade_drag && !c.mouse_left) {  // let go: the point lands there
        const bool moved = std::fabs(c.mouse_x - press_x) + std::fabs(c.mouse_y - press_y) > 4;
        if (moved && hit && invade_point >= 0 && invade_point < int(points.size()))
            out.push_back(kind + "move " + std::to_string(invade_point) + " " + two(hit_at[0], hit_at[2]));
        invade_drag = 0;
    }
    auto point_of = [&](const std::vector<FencePoint>& all, bool mine, size_t i, double& x, double& z) {  // the dragged one follows the mouse
        x = all[i].x, z = all[i].z;
        if (mine && invade_drag && hit && int(i) == invade_point) x = hit_at[0], z = hit_at[2];
    };
    const std::vector<FencePoint>& border = edits.base().border;
    for (size_t i = 0; border.size() > 1 && i < border.size(); i++) {  // the loop: the last point back to the first
        double x0, z0, x1, z1;
        point_of(border, invade_border, i, x0, z0), point_of(border, invade_border, (i + 1) % border.size(), x1, z1);
        float a, b, cx, cy;
        if (at(x0, z0, a, b) && at(x1, z1, cx, cy)) line(a, b, cx, cy, BORDER, invade_border ? 3.0f : 2.0f);
    }
    for (int which = 0; which < 2; which++) {
        const bool is_border = which == 1, mine = is_border == invade_border;
        const std::vector<FencePoint>& all = is_border ? border : edits.base().entries;
        for (size_t i = 0; i < all.size(); i++) {
            double x, z;
            point_of(all, mine, i, x, z);
            float sx, sy;
            if (!at(x, z, sx, sy)) continue;
            const bool lit = mine && (int(i) == invade_point || (!invade_drag && int(i) == invade_hover));
            const uint32_t color = lit ? CHOSEN : is_border ? BORDER : ENTRY;
            const float s = is_border ? 5.0f : 12.0f;
            if (is_border) {
                line(sx - s, sy - s, sx + s, sy - s, color, 2), line(sx + s, sy - s, sx + s, sy + s, color, 2);
                line(sx + s, sy + s, sx - s, sy + s, color, 2), line(sx - s, sy + s, sx - s, sy - s, color, 2);
                continue;
            }
            for (int k = 0; k < 16; k++) {
                const float u = float(k) * 0.3926991f, v = float(k + 1) * 0.3926991f;
                line(sx + s * std::cos(u), sy + s * std::sin(u), sx + s * std::cos(v), sy + s * std::sin(v), color, 3);
            }
            gizmo_labels.push_back({sx - 4, sy - 9, std::to_string(i + 1)});
        }
    }
}
