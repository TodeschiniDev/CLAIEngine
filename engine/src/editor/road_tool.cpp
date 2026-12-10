// The editor's road tool. Points and handles are lines on top of everything (like the gizmo), picked in screen
// pixels: what is under the mouse lights up before the click; a click just beside one does nothing (no point
// made by mistake). While dragging (or before adding a point) the road as it will be shows in light blue.
#include "editor.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

constexpr uint32_t rgba(int r, int g, int b, int a = 255) { return uint32_t(a) << 24 | uint32_t(b) << 16 | uint32_t(g) << 8 | uint32_t(r); }
const uint32_t POINT = rgba(255, 140, 30), CHOSEN = rgba(255, 215, 40), HANDLE = rgba(235, 60, 200);
const uint32_t PREVIEW = rgba(60, 220, 255), DARK = rgba(15, 15, 15, 170);
constexpr float PICK = 12, NEAR_MISS = 26;  // pixels: picks within PICK; between the two, a click does nothing

std::string two(float a, float b) {
    char s[64];
    std::snprintf(s, sizeof s, "%.2f %.2f", a, b);
    return s;
}

// Ground points to window pixels, and lines with a dark border so they read on any ground.
struct RoadLines {
    const View& view;
    int width, height;
    const TerrainConfig& ground;
    std::vector<Editor::Line>& lines;

    bool at(double x, double z, float& sx, float& sy) const {
        const float p[3] = {float(x), float(terrain_height(ground, x, z)) + 0.3f, float(z)};
        return view.to_screen(p, width, height, sx, sy);
    }
    void line(float x0, float y0, float x1, float y1, uint32_t color, float thick) const {
        lines.push_back({x0, y0, x1, y1, DARK, thick + 2});
        lines.push_back({x0, y0, x1, y1, color, thick});
    }
    void square(float x, float y, float r, uint32_t color, float thick) const {
        line(x - r, y - r, x + r, y - r, color, thick), line(x + r, y - r, x + r, y + r, color, thick);
        line(x + r, y + r, x - r, y + r, color, thick), line(x - r, y + r, x - r, y - r, color, thick);
    }
    void circle(float x, float y, float r, uint32_t color, float thick) const {
        for (int i = 0; i < 12; i++) {
            const float a = float(i) * 0.5235988f, b = float(i + 1) * 0.5235988f;
            line(x + r * std::cos(a), y + r * std::sin(a), x + r * std::cos(b), y + r * std::sin(b), color, thick);
        }
    }
    // The middle and both sides of a road (every 2 m), without the dark border.
    void road(const Road& r, uint32_t color) const {
        std::vector<double> xs, zs;
        road_middle(r, xs, zs);
        const double half = r.width / 2;
        for (int side = -1; side <= 1; side++) {
            float px = 0, py = 0;
            bool had = false;
            for (size_t k = 0; k < xs.size(); k += (k + 2 < xs.size() ? 2 : 1)) {
                const size_t a = k ? k - 1 : 0, b = std::min(k + 1, xs.size() - 1);
                const double dx = xs[b] - xs[a], dz = zs[b] - zs[a], len = std::max(1e-6, std::hypot(dx, dz));
                float sx, sy;
                const bool ok = at(xs[k] - dz / len * half * side, zs[k] + dx / len * half * side, sx, sy);
                if (ok && had) lines.push_back({px, py, sx, sy, color, side ? 2.5f : 1.5f});
                px = sx, py = sy, had = ok;
                if (k + 1 == xs.size()) break;
            }
        }
    }
};

}  // namespace

// The right button let go without the view moving (no mouse travel, no WASD/Q/E): a click.
bool Editor::right_click(const Controls& c) {
    if (c.mouse_right) {
        const PlayerInput& k = c.player[0];
        if (!right_held) right_travel = 0;
        right_held = true;
        right_travel += std::fabs(c.mouse_dx) + std::fabs(c.mouse_dy) + (k.forward || k.backward || k.left || k.right || c.turn_left || c.turn_right ? 100 : 0);
        return false;
    }
    const bool click = right_held && right_travel < 4;
    right_held = false;
    return click;
}

// With the first point chosen (of an open road with more points), new points go before it.
bool Editor::at_start(const Road* r) const { return r && !r->closed && r->points.size() >= 2 && road_point == 0; }

// A click on the chosen road's own asphalt puts a point there, between the two it lies between (-1: not on it).
int Editor::insert_at(const Road* r) const {
    double d = 0;
    if (!r || r->points.size() < 2) return -1;
    const size_t piece = road_piece_near(*r, road_at[0], road_at[2], d);
    return d <= r->width / 2 ? int(piece) + 1 : -1;
}

void Editor::road_input(const World& w, const Controls& c, const View& view, int width, int height, std::vector<std::string>& out) {
    road_hit = false;
    if (!road_tool || !w.terrain.enabled) {
        road_drag = road_hover = 0;
        return;
    }
    float from[3], dir[3];
    view.ray(c.mouse_x, c.mouse_y, width, height, from, dir);
    road_hit = ground_hit(w, from, dir, road_at);
    if (roundabout_input(w, c, view, width, height, out)) return;
    const Road* r = edits.road(road);
    if (c.toggle_pause && r) {  // Esc: no road chosen (the next click starts a new one)
        road.clear(), road_point = -1, r = nullptr;
        message = "nenhuma estrada escolhida: o próximo clique começa uma nova";
    }
    if (r && (road_point < 0 || road_point >= int(r->points.size()))) road_point = int(r->points.size()) - 1;
    if (c.erase && r && c.fast) out.push_back("road_delete " + road);  // Shift+Delete: the whole road
    else if (c.erase && r && road_point >= 0) out.push_back("road_erase " + road + " " + std::to_string(road_point));
    const RoadLines o{view, width, height, w.terrain, gizmo_lines};
    const bool away = c.mouse_away && !road_drag;  // over a panel: nothing lit, no preview
    if (away) road_hover = 0, road_near = false;
    if (!road_drag && !away) {  // what is under the mouse: 1 a point, 2 / 3 a handle end of the chosen point
        road_hover = 0, road_near = false;
        float best = NEAR_MISS;
        auto consider = [&](double x, double z, int kind, const std::string& name, int i) {
            float sx, sy;
            if (!o.at(x, z, sx, sy)) return;
            if (const float d = std::hypot(sx - c.mouse_x, sy - c.mouse_y); d < best) best = d, road_hover = kind, hover_road = name, hover_point = i;
        };
        if (r && road_point >= 0) {
            const RoadPoint& p = r->points[size_t(road_point)];
            double hx, hz;
            road_handle(*r, size_t(road_point), hx, hz);
            consider(p.x + hx, p.z + hz, 2, road, road_point), consider(p.x - hx, p.z - hz, 3, road, road_point);
        }
        for (const Road& each : edits.roads())
            for (size_t i = 0; i < each.points.size(); i++) consider(each.points[i].x, each.points[i].z, 1, each.name, int(i));
        if (road_hover && best >= PICK) road_hover = 0, road_near = true;
    }
    if (right_click(c) && !away) {  // right click: the point under the mouse goes; with Shift, its whole road
        std::string under = road_hover == 1 ? hover_road : "";
        for (const Road& each : edits.roads()) {
            double d = 0;
            if (under.empty() && c.fast && road_hit && each.points.size() >= 2 && (road_piece_near(each, road_at[0], road_at[2], d), d <= each.width / 2)) under = each.name;
        }
        if (c.fast && !under.empty()) out.push_back("road_delete " + under);
        else if (road_hover == 1) out.push_back("road_erase " + hover_road + " " + std::to_string(hover_point));
        else message = c.fast ? "Shift + clique direito em cima de uma estrada a apaga" : "clique direito em cima de um ponto o apaga";
    }
    // Where the next point would land (snapped: road_snap.cpp), joined to the last point (or the first).
    float place[3] = {road_at[0], road_at[1], road_at[2]};
    const bool adding = road_hit && !road_drag && !road_hover && !road_near && !away && insert_at(r) < 0;
    if (adding) {
        const int last = r ? int(r->points.size()) - 1 : -1, anchor = at_start(r) ? 0 : last;
        road_snap(w, view, width, height, c, anchor, at_start(r) ? 1 : last - 1, -1, place);
    }
    if (c.mouse_left_down) {
        press_x = c.mouse_x, press_y = c.mouse_y;
        if (road_hover) {
            road_drag = road_hover;
            if (road_hover == 1) road = hover_road, road_point = hover_point;
        } else if (road_near) {
            message = "quase num ponto: clique em cima dele (ele acende) ou mais longe para criar outro";
        } else if (road_hit) {
            const float* at = place;
            if (const int i = insert_at(r); i >= 0) out.push_back("road_insert " + road + " " + std::to_string(i) + " " + two(road_at[0], road_at[2]));
            else if (r) out.push_back("road_add " + road + " " + two(at[0], at[2]) + (at_start(r) ? " start" : ""));
            else {
                char b[96];
                std::snprintf(b, sizeof b, "road_new %s %.2f %.2f %.2f", road_kind.c_str(), road_width, at[0], at[2]);
                out.push_back(b);
            }
        }
    }
    r = edits.road(road);
    const bool point_ok = r && road_point >= 0 && road_point < int(r->points.size());
    // The road as it will be: the dragged point or handle where the mouse is, or the next point to be added.
    Road next;
    bool show = false;
    if (road_drag && road_hit && point_ok) {
        next = *r, show = true;
        RoadPoint& p = next.points[size_t(road_point)];
        if (road_drag == 1) {  // joined to the point before it (or after, for the first one)
            const int i = road_point, size = int(r->points.size()), anchor = i > 0 ? i - 1 : (i + 1 < size ? i + 1 : -1);
            road_snap(w, view, width, height, c, anchor, anchor == i - 1 ? i - 2 : i + 2, i, place);
            p.x = place[0], p.z = place[2];
        }
        const float sign = road_drag == 2 ? 1.0f : -1.0f;
        if (road_drag > 1) p.manual = true, p.hx = sign * (road_at[0] - p.x), p.hz = sign * (road_at[2] - p.z);
    } else if (!road_drag && !away && !road_hover && !road_near && road_hit && r && !r->points.empty()) {
        const float* at = place;
        next = *r, show = true;
        if (const int i = insert_at(r); i >= 0) next.points.insert(next.points.begin() + i, RoadPoint{road_at[0], road_at[2]});
        else if (at_start(r)) next.points.insert(next.points.begin(), RoadPoint{at[0], at[2]});
        else next.points.push_back({at[0], at[2]});
    }
    if (show && next.points.size() >= 2) o.road(next, road_drag ? PREVIEW : (PREVIEW & 0x00ffffff) | 0x90000000u);
    if (road_drag && !c.mouse_left) {  // let go: the point or the handle lands there
        const bool moved = std::fabs(c.mouse_x - press_x) + std::fabs(c.mouse_y - press_y) > 4;
        if (moved && road_hit && point_ok) {
            const RoadPoint& p = next.points[size_t(road_point)];
            if (road_drag == 1) out.push_back("road_move " + road + " " + std::to_string(road_point) + " " + two(float(p.x), float(p.z)));
            else out.push_back("road_handle " + road + " " + std::to_string(road_point) + " " + two(float(p.hx), float(p.hz)));
        }
        road_drag = 0;
    }
    // The points (squares) and the chosen point's handles (pink line, round ends); lit when under the mouse.
    const Road* shown = show && road_drag ? &next : r;
    for (const Road& each : edits.roads()) {
        const Road& rr = shown && each.name == road ? *shown : each;
        for (size_t i = 0; i < rr.points.size(); i++) {
            float sx, sy;
            if (!o.at(rr.points[i].x, rr.points[i].z, sx, sy)) continue;
            const bool chosen = rr.name == road && int(i) == road_point;
            const bool lit = (road_drag == 1 && chosen) || (!road_drag && road_hover == 1 && hover_road == rr.name && hover_point == int(i));
            o.square(sx, sy, chosen ? 7.0f : rr.name == road ? 5.0f : 4.0f, lit || chosen ? CHOSEN : POINT, lit ? 3.5f : 2.0f);
            if (!chosen) continue;
            double hx, hz;
            road_handle(rr, i, hx, hz);
            for (int k = 2; k <= 3; k++) {
                const double s = k == 2 ? 1 : -1;
                float ex, ey;
                if (!o.at(rr.points[i].x + hx * s, rr.points[i].z + hz * s, ex, ey)) continue;
                const bool on = road_drag ? road_drag == k : road_hover == k;
                o.line(sx, sy, ex, ey, HANDLE, 2);
                o.circle(ex, ey, on ? 8.0f : 6.0f, on ? CHOSEN : HANDLE, on ? 3.5f : 2.0f);
            }
        }
    }
}
