// The editor's gizmo: three arrows (move along x, y, z) and a ring (turn) over the selected object. Seen as
// lines on top of everything (the panels draw gizmo_lines); picked in screen pixels; dragged in the world.
#include "editor.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

constexpr uint32_t rgba(int r, int g, int b, int a = 255) { return uint32_t(a) << 24 | uint32_t(b) << 16 | uint32_t(g) << 8 | uint32_t(r); }
const uint32_t AXIS_COLOR[4] = {rgba(235, 70, 70), rgba(90, 210, 90), rgba(70, 135, 245), rgba(220, 220, 220)};
const uint32_t ACTIVE = rgba(255, 200, 40);  // yellow = the part under the mouse or being dragged
const float AXES[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
constexpr int RING_STEPS = 48;

std::string fixed(float v) {
    char b[24];
    std::snprintf(b, sizeof b, "%.2f", v);
    return b;
}

float segment_distance(float px, float py, const Editor::Line& l) {
    const float dx = l.x1 - l.x0, dy = l.y1 - l.y0, len2 = dx * dx + dy * dy;
    const float t = len2 > 0 ? std::clamp(((px - l.x0) * dx + (py - l.y0) * dy) / len2, 0.0f, 1.0f) : 0;
    return std::hypot(l.x0 + dx * t - px, l.y0 + dy * t - py);
}

// Where along the axis line (c + t * a) the mouse ray passes closest. False: the ray runs along the axis.
bool along_axis(const float c[3], const float a[3], const float from[3], const float dir[3], float& t) {
    const float w0[3] = {from[0] - c[0], from[1] - c[1], from[2] - c[2]};
    const float b = a[0] * dir[0] + a[1] * dir[1] + a[2] * dir[2], d = dir[0] * w0[0] + dir[1] * w0[1] + dir[2] * w0[2];
    const float e = a[0] * w0[0] + a[1] * w0[1] + a[2] * w0[2], denom = 1 - b * b;
    if (denom < 1e-4f) return false;
    t = (e - b * d) / denom;
    return true;
}

// Angle (degrees, as yaw: local x -> (cos, 0, -sin)) where the mouse ray meets the flat plane through c.
bool ring_angle(const float c[3], const float from[3], const float dir[3], float& angle) {
    if (std::fabs(dir[1]) < 1e-4f) return false;
    const float s = (c[1] - from[1]) / dir[1];
    if (s <= 0) return false;
    angle = std::atan2(-(from[2] + dir[2] * s - c[2]), from[0] + dir[0] * s - c[0]) * 180 / 3.14159265f;
    return true;
}

}  // namespace

bool Editor::gizmo_input(const View& view, const Controls& c, int width, int height, std::vector<std::string>& out) {
    gizmo_lines.clear(), gizmo_labels.clear(), moved.on = false;
    const Placement* p = edits.find(selected);
    if (!p || brush != none || road_tool || patrol_tool || paint_tool || fence_tool || invade_tool || placing() || player_pick) {
        gizmo_drag = gizmo_hover = 0;
        return false;
    }
    float from[3], dir[3], eye[3];
    view.ray(c.mouse_x, c.mouse_y, width, height, from, dir);
    view.eye(eye);
    const float* now = gizmo_drag ? gizmo_now : nullptr;
    float home[4] = {float(p->x), float(p->y), float(p->z), float(p->yaw)};
    if (many()) set_middle(home), home[3] = 0;  // several: from the middle of their base
    const float at[3] = {now ? now[0] : home[0], now ? now[1] : home[1], now ? now[2] : home[2]};
    const float size = std::clamp(0.18f * std::hypot(at[0] - eye[0], at[1] - eye[1], at[2] - eye[2]), 0.5f, 50.0f);
    if (gizmo_drag) {  // follow the mouse; let go: one command
        if (float t; gizmo_drag <= 3 && along_axis(gizmo_from, AXES[gizmo_drag - 1], from, dir, t)) {
            const int k = gizmo_drag - 1;
            float v = gizmo_from[k] + t - gizmo_grab;
            const float step = k == 1 ? (grid ? 0.25f : 0.05f) : (grid ? grid_step : 0.05f);
            gizmo_now[k] = std::round(v / step) * step;
            if (many()) {  // a building keeps its own lines: whole steps from where it is
                const float s = k == 1 ? 0.25f : 0.5f, near = grid ? s : 0.05f;
                gizmo_now[k] = gizmo_from[k] + std::round((v - gizmo_from[k]) / near) * near;
            }
        } else if (float a; gizmo_drag == 4 && ring_angle(gizmo_from, from, dir, a)) {
            const float step = grid ? 15.0f : 1.0f;
            gizmo_now[3] = std::round((gizmo_from[3] + a - gizmo_grab) / step) * step;
        }
        moved = {true, {gizmo_now[0] - gizmo_from[0], gizmo_now[1] - gizmo_from[1], gizmo_now[2] - gizmo_from[2]}, gizmo_now[3] - gizmo_from[3],
                 {gizmo_from[0], gizmo_from[1], gizmo_from[2]}};
        if (!c.mouse_left && many()) {
            const std::string who = edits.set_text(chosen);
            if (gizmo_drag == 4 && moved.turn != 0) out.push_back("spin " + who + " " + fixed(moved.turn) + " " + fixed(gizmo_from[0]) + " " + fixed(gizmo_from[2]));
            if (gizmo_drag <= 3 && (moved.by[0] != 0 || moved.by[1] != 0 || moved.by[2] != 0))
                out.push_back("shift " + who + " " + fixed(moved.by[0]) + " " + fixed(moved.by[1]) + " " + fixed(moved.by[2]));
            gizmo_drag = 0;
        }
        if (!c.mouse_left) {
            if (gizmo_drag && gizmo_drag <= 3 && (gizmo_now[0] != gizmo_from[0] || gizmo_now[1] != gizmo_from[1] || gizmo_now[2] != gizmo_from[2]))
                out.push_back("move " + selected + " " + fixed(gizmo_now[0]) + " " + fixed(gizmo_now[1]) + " " + fixed(gizmo_now[2]));
            if (gizmo_drag == 4 && gizmo_now[3] != gizmo_from[3]) out.push_back("turn " + selected + " " + fixed(gizmo_now[3]));
            gizmo_drag = 0;
        }
    }
    // The lines: arrows (with a head) and the ring, in window pixels.
    float cx, cy;
    if (!view.to_screen(at, width, height, cx, cy)) return false;
    std::vector<std::vector<Line>> parts(4);
    for (int k = 0; k < 3; k++) {
        float tip[3] = {at[0], at[1], at[2]}, back[3] = {at[0], at[1], at[2]};
        tip[k] += size, back[k] += size * 0.82f;
        float tx, ty, bx, by;
        if (!view.to_screen(tip, width, height, tx, ty) || !view.to_screen(back, width, height, bx, by)) continue;
        const float hx = -(ty - by) * 0.45f, hy = (tx - bx) * 0.45f;  // across the head
        parts[size_t(k)] = {{cx, cy, tx, ty, 0, 3}, {tx, ty, bx + hx, by + hy, 0, 3}, {tx, ty, bx - hx, by - hy, 0, 3}};
    }
    float px = 0, py = 0;
    for (int i = 0; i <= RING_STEPS; i++) {
        const float a = float(i) * 6.2831853f / RING_STEPS, q[3] = {at[0] + 0.75f * size * std::cos(a), at[1], at[2] + 0.75f * size * std::sin(a)};
        float x, y;
        if (!view.to_screen(q, width, height, x, y)) continue;
        if (i) parts[3].push_back({px, py, x, y, 0, 2});
        px = x, py = y;
    }
    if (!gizmo_drag) {  // which part is under the mouse
        gizmo_hover = 0;
        float best = 10;
        for (int k = 0; k < 4; k++)
            for (const Line& l : parts[size_t(k)])
                if (float d = segment_distance(c.mouse_x, c.mouse_y, l); d < best) best = d, gizmo_hover = k + 1;
    }
    for (int k = 0; k < 4; k++)
        for (Line l : parts[size_t(k)]) {
            const bool active = gizmo_drag ? gizmo_drag == k + 1 : gizmo_hover == k + 1;
            l.color = active ? ACTIVE : AXIS_COLOR[k], l.thick += active ? 2 : 0;
            gizmo_lines.push_back(l);
        }
    if (c.mouse_left_down && gizmo_hover && !gizmo_drag) {  // grab it
        gizmo_drag = gizmo_hover;
        for (int i = 0; i < 4; i++) gizmo_from[i] = gizmo_now[i] = home[i];
        if (gizmo_drag <= 3) {
            float t = 0;
            along_axis(gizmo_from, AXES[gizmo_drag - 1], from, dir, t);
            gizmo_grab = t;
        } else if (!ring_angle(gizmo_from, from, dir, gizmo_grab)) {
            gizmo_drag = 0;
        }
        return gizmo_drag != 0;
    }
    return gizmo_drag != 0;
}
