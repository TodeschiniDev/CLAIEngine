// The Muros tool: click point by point, as the road tool; the wall stands up at once, over the ground. The gate button
// armed: each click on a wall opens a gap there, until Esc or the button again. Points (squares) and gaps (circles) are picked in screen pixels.
#include "editor.h"
#include "fence.h"
#include "power_grid.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

constexpr uint32_t rgba(int r, int g, int b, int a = 255) { return uint32_t(a) << 24 | uint32_t(b) << 16 | uint32_t(g) << 8 | uint32_t(r); }
const uint32_t NO = rgba(255, 30, 20), PLUG = rgba(255, 210, 40), PLUGGED = rgba(70, 230, 90), WALL_POINT = rgba(215, 215, 225), CABLE_POINT = rgba(70, 165, 255), CHOSEN = rgba(255, 215, 40), PREVIEW = rgba(60, 220, 255), GAP = rgba(235, 60, 200), DARK = rgba(15, 15, 15, 170);
constexpr float PICK = 12;  // pixels

std::string two(double a, double b) {
    char s[64];
    std::snprintf(s, sizeof s, "%.3f %.3f", a, b);
    return s;
}

FencePoint middle_of(const Fence& f, const FenceGap& g) {
    const FencePoint &a = f.points[size_t(g.stretch)], &b = f.points[size_t(g.stretch + 1) % f.points.size()];
    return {a.x + (b.x - a.x) * g.along, a.z + (b.z - a.z) * g.along};
}

// Ground points to window pixels; lines with a dark border.
struct Draw {
    const World& w;
    const View& view;
    int width, height;
    std::vector<Editor::Line>& lines;
    std::vector<Editor::Label>& labels;

    bool at(double x, double z, double up, float& sx, float& sy) const {
        const float p[3] = {float(x), float((w.terrain.enabled ? terrain_height(w.terrain, x, z) : 0) + up), float(z)};
        return view.to_screen(p, width, height, sx, sy);
    }
    void line(float x0, float y0, float x1, float y1, uint32_t color, float thick) const {
        lines.push_back({x0, y0, x1, y1, DARK, thick + 2}), lines.push_back({x0, y0, x1, y1, color, thick});
    }
    // A point's mark by kind (owner, 17/12/2026: roads keep the orange square): a power line's a blue diamond, a wall's a
    // light triangle.
    void mark(const FencePoint& p, bool cable, float s, uint32_t color, float thick) const {
        float x, y;
        if (!at(p.x, p.z, 0.3, x, y)) return;
        if (cable) {
            s *= 1.35f;
            line(x, y - s, x + s, y, color, thick), line(x + s, y, x, y + s, color, thick);
            line(x, y + s, x - s, y, color, thick), line(x - s, y, x, y - s, color, thick);
        } else {
            s *= 1.3f;
            line(x, y - s, x + s, y + s * 0.8f, color, thick), line(x + s, y + s * 0.8f, x - s, y + s * 0.8f, color, thick);
            line(x - s, y + s * 0.8f, x, y - s, color, thick);
        }
    }
    void circle(const FencePoint& p, float s, uint32_t color, float thick) const {
        float x, y;
        if (!at(p.x, p.z, 0.3, x, y)) return;
        for (int k = 0; k < 12; k++) {
            const float u = float(k) * 0.5235988f, v = u + 0.5235988f;
            line(x + s * std::cos(u), y + s * std::sin(u), x + s * std::cos(v), y + s * std::sin(v), color, thick);
        }
    }
    void ring(const FencePoint& c, double radius, uint32_t color) const {  // on the ground, radius in m
        float x0 = 0, y0 = 0, x1, y1;
        bool had = false;
        for (int k = 0; k <= 32; k++) {
            const double a = k * 3.14159265358979323846 / 16;
            const bool seen = at(c.x + radius * std::cos(a), c.z + radius * std::sin(a), 0.1, x1, y1);
            if (seen && had) lines.push_back({x0, y0, x1, y1, color, 1.5f});
            had = seen, x0 = x1, y0 = y1;
        }
    }
    // Where a stretch will be: its foot, its top, both ends, and how long it is.
    void stretch(const FencePoint& a, const FencePoint& b, double tall) const {
        const double length = std::hypot(b.x - a.x, b.z - a.z);
        const int n = std::max(1, int(std::ceil(length / 2)));
        float before[4] = {0, 0, 0, 0}, now[4];
        bool had = false;
        for (int i = 0; i <= n; i++) {
            const double t = double(i) / n, x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;
            const bool seen = at(x, z, 0.05, now[0], now[1]) && at(x, z, tall, now[2], now[3]);
            if (seen && (i == 0 || i == n)) line(now[0], now[1], now[2], now[3], PREVIEW, 2);
            if (seen && had) line(before[0], before[1], now[0], now[1], PREVIEW, 2), line(before[2], before[3], now[2], now[3], PREVIEW, 2);
            had = seen, std::copy(now, now + 4, before);
        }
        float x, y;
        char text[32];
        std::snprintf(text, sizeof text, "%.1f m", length);
        if (at((a.x + b.x) / 2, (a.z + b.z) / 2, tall, x, y)) labels.push_back({x, y - 18, text});
    }
};

}  // namespace

// What the mouse is on: a wall's own face counts, not the ground behind it. "" = no wall (or its foot) there.
std::string Editor::fence_under(const World& w, const float from[3], const float dir[3], bool& hit, float place[3]) const {
    hit = ground_hit(w, from, dir, place);
    Vector3 touched;
    float normal[3];
    uint32_t body = PhysicsWorld::NO_BODY;
    const Vector3 a{from[0], from[1], from[2]}, b{a.x + dir[0] * 600.0, a.y + dir[1] * 600.0, a.z + dir[2] * 600.0};
    if (w.physics.surface(a, b, touched, normal, body))
        for (const Object& o : w.state.objects)
            if (o.body == body && o.archetype.rfind("fence_", 0) == 0) {
                place[0] = float(touched.x), place[2] = float(touched.z), hit = true;
                return o.name.substr(0, o.name.rfind('_'));
            }
    double along = 0, away = 0;
    for (const Fence& f : edits.fences())
        if (hit && fence_near(f, place[0], place[2], along, away) >= 0 && away < 0.4) return f.name;  // at its foot, or in a gap
    return "";
}

void Editor::fence_input(const World& w, const Controls& c, const View& view, int width, int height, std::vector<std::string>& out) {
    edits.ground = [&w](double x, double z) { return w.terrain.enabled ? terrain_height(w.terrain, x, z) : 0.0; };
    if (!fence_tool) {
        fence_drag = fence_gate = false, fence_hover = gap_hover = -1;
        return;
    }
    const Draw draw{w, view, width, height, gizmo_lines, gizmo_labels};
    float from[3], dir[3], place[3];
    bool hit = false;
    view.ray(c.mouse_x, c.mouse_y, width, height, from, dir);
    const std::string on_wall = fence_under(w, from, dir, hit, place);
    const Fence* r = edits.fence(fence);
    if (c.toggle_pause) {  // Esc
        if (fence_gate) fence_gate = false;
        else if (r) fence.clear(), fence_point = -1, r = nullptr, message = "nenhum muro escolhido: o próximo clique começa outro";
    }
    if (r && (fence_point < 0 || fence_point >= int(r->points.size()))) fence_point = int(r->points.size()) - 1;
    if (r && fence_gap >= int(r->gaps.size())) fence_gap = -1;
    if (c.erase && r && c.fast) out.push_back("fence_delete " + fence);
    else if (c.erase && r && fence_gap >= 0) out.push_back("fence_gate_erase " + fence + " " + std::to_string(fence_gap));
    else if (c.erase && r) out.push_back("fence_erase " + fence + " " + std::to_string(fence_point));
    const bool away = c.mouse_away && !fence_drag;
    if (!fence_drag) {  // the point or the gap under the mouse
        fence_hover = gap_hover = -1;
        float best = PICK;
        auto consider = [&](const FencePoint& p, const std::string& name, int point, int gap) {
            float sx, sy;
            if (away || !draw.at(p.x, p.z, 0.3, sx, sy)) return;
            if (const float d = std::hypot(sx - c.mouse_x, sy - c.mouse_y); d < best) best = d, fence_hover = point, gap_hover = gap, hover_fence = name;
        };
        for (const Fence& f : edits.fences()) {
            for (size_t i = 0; i < f.points.size(); i++) consider(f.points[i], f.name, int(i), -1);
            for (size_t i = 0; i < f.gaps.size(); i++) consider(middle_of(f, f.gaps[i]), f.name, -1, int(i));
        }
    }
    const bool free_spot = !away && hit && fence_hover < 0 && gap_hover < 0;
    const Fence* under = edits.fence(on_wall);
    double along = 0, apart = 0;
    const int stretch = under ? fence_near(*under, place[0], place[2], along, apart) : -1;
    if (stretch >= 0) {  // exactly on the wall's line
        const FencePoint p = middle_of(*under, {stretch, along, 0});
        place[0] = float(p.x), place[2] = float(p.z);
    } else {
        snap(place);  // the buildings' grid (G)
    }
    // A power line: the buildings' connection points, yellow (the building has none reached: all four) or green (the one it
    // takes power at; the others hidden); a pole put near a free one goes to its spot, OUT m from the wall. Where a pole
    // can't go (near a road, a building's second point, a new line away from the network): a red X, and the click is refused.
    const bool cable = (r && r->kind == "cable") || (!r && fence_look == "cable");
    std::string refused;
    if (cable) {
        const std::string& kind = edits.cable_rule().point;
        for (const std::string& g : edits.groups()) {
            const auto on = edits.plugged(g);
            for (const Placement& q : edits.placed()) {
                if (kind.empty() || q.archetype != kind || q.group != g) continue;
                const bool mine = std::find(on.begin(), on.end(), &q) != on.end();
                if (!on.empty() && !mine) continue;
                draw.circle({q.x, q.z}, 9, mine ? PLUGGED : PLUG, 3);
                draw.ring({q.x, q.z}, POWER_NEAR, mine ? PLUGGED : PLUG);
                const Edits::Bounds b = edits.bounds(edits.pieces_of(g));
                const FencePoint spot = power_out(q, (b.x0 + b.x1) / 2, (b.z0 + b.z1) / 2, POWER_OUT);
                if (stretch < 0 && hit && std::hypot(place[0] - spot.x, place[2] - spot.z) < 3) place[0] = float(spot.x), place[2] = float(spot.z);
            }
        }
        // Lamp posts (cables{ poles }) near the mouse only (owner: marks all over pulled the eye): yellow, green when in a
        // line; a pole put near one is that post.
        const PowerGrid grid = edits.power_nets();
        for (const Placement& q : edits.placed()) {
            const auto& kinds = edits.cable_rule().poles;
            if (std::find(kinds.begin(), kinds.end(), q.archetype) == kinds.end()) continue;
            if (!hit || std::hypot(place[0] - q.x, place[2] - q.z) > 12) continue;
            const bool on = std::any_of(grid.poles.begin(), grid.poles.end(), [&](const auto& net) { return std::find(net.begin(), net.end(), q.name) != net.end(); });
            draw.circle({q.x, q.z}, 7, on ? PLUGGED : PLUG, 3);
            if (stretch < 0 && hit && std::hypot(place[0] - q.x, place[2] - q.z) < 1.5) place[0] = float(q.x), place[2] = float(q.z);
        }
        if (hit && (fence_drag || (fence_hover < 0 && gap_hover < 0 && !away))) {
            refused = fence_drag ? (edits.near_road(place[0], place[2]) ? "perto demais da estrada" : "") : edits.pole_problem(place[0], place[2]);
            if (refused.empty() && !r && !edits.pole_powered(place[0], place[2])) refused = "o fio começa num poste ou prédio ligado ao gerador";
            const FencePoint here{place[0], place[2]};
            auto low = [&](size_t i) { return edits.wire_low(r->points[i], here, r->height); };
            if (refused.empty() && r && r->kind == "cable" && !r->points.empty()) {
                const size_t n = r->points.size(), i = size_t(std::clamp(fence_point, 0, int(n) - 1));
                const bool is_low = fence_drag ? (i > 0 && low(i - 1)) || (i + 1 < n && low(i + 1))
                                               : low(fence_point > 0 && fence_point + 1 < int(n) ? i : fence_point == 0 && n > 1 ? 0 : n - 1);
                if (is_low) refused = "o fio passaria a menos de 3 m do chão: ponha um poste no alto";
            }
        }
    } else if (hit && !fence_gate && (fence_drag || (fence_hover < 0 && gap_hover < 0 && !away)) && edits.near_building(place[0], place[2])) {
        refused = "muro a menos de 3 m de um prédio";
    }
    float rx, ry;
    if (!refused.empty() && draw.at(place[0], place[2], 0.3, rx, ry))
        draw.line(rx - 9, ry - 9, rx + 9, ry + 9, NO, 4), draw.line(rx - 9, ry + 9, rx + 9, ry - 9, NO, 4);
    if (right_click(c) && !away) {
        const std::string whole = fence_hover >= 0 || gap_hover >= 0 ? hover_fence : on_wall;
        if (c.fast && !whole.empty()) out.push_back("fence_delete " + whole);
        else if (fence_hover >= 0) out.push_back("fence_erase " + hover_fence + " " + std::to_string(fence_hover));
        else if (gap_hover >= 0) out.push_back("fence_gate_erase " + hover_fence + " " + std::to_string(gap_hover));
        else message = "clique direito num ponto ou num vão o apaga; com Shift, o muro inteiro";
    }
    const bool before_first = r && fence_point == 0 && r->points.size() > 1;  // the first point chosen: the next goes before it
    const bool middle = r && r->kind == "cable" && fence_point > 0 && fence_point + 1 < int(r->points.size());  // a power line's pole in between
    if (c.mouse_left_down && !away) {
        press_x = c.mouse_x, press_y = c.mouse_y;
        if (fence_hover >= 0) fence_drag = true, fence = hover_fence, fence_point = fence_hover, fence_gap = -1;
        else if (gap_hover >= 0) fence = hover_fence, fence_gap = gap_hover;
        else if (!refused.empty() && !under) message = refused;
        else if (fence_gate && stretch < 0) message = "clique em cima de um muro para abrir o vão (Esc cancela)";
        else if (fence_gate) out.push_back("fence_gate " + on_wall + " " + std::to_string(stretch) + " " + two(along, gate_width) + (gate_leaf ? " 1" : ""));  // stays armed: more gaps (Esc ends)
        else if (under && on_wall == fence) out.push_back("fence_insert " + fence + " " + std::to_string(stretch + 1) + " " + two(place[0], place[2]));
        else if (under && !r) fence = on_wall, fence_point = -1;  // none chosen: this one now
        else if (hit && r && r->closed) message = "este muro está fechado: Esc e clique para começar outro";
        else if (hit && r && middle) out.push_back("cable_branch " + fence + " " + std::to_string(fence_point) + " " + two(place[0], place[2]));  // a line from any pole
        else if (hit && r) out.push_back((before_first ? "fence_insert " + fence + " 0 " : "fence_add " + fence + " ") + two(place[0], place[2]));
        else if (hit) out.push_back("fence_new " + fence_look + " " + two(fence_height, place[0]) + " " + two(place[2], 0).substr(0, two(place[2], 0).find(' ')));
    }
    r = edits.fence(fence);
    const bool point_ok = r && fence_point >= 0 && fence_point < int(r->points.size());
    if (fence_drag && !c.mouse_left) {  // let go: the point lands there
        if (std::fabs(c.mouse_x - press_x) + std::fabs(c.mouse_y - press_y) > 4 && hit && point_ok)
            out.push_back("fence_move " + fence + " " + std::to_string(fence_point) + " " + two(place[0], place[2]));
        fence_drag = false;
    }
    const FencePoint mouse{place[0], place[2]};
    if (fence_drag && hit && point_ok) {
        const int n = int(r->points.size()), i = fence_point;
        if (i > 0 || r->closed) draw.stretch(r->points[size_t((i + n - 1) % n)], mouse, r->height);
        if (i + 1 < n || r->closed) draw.stretch(mouse, r->points[size_t((i + 1) % n)], r->height);
    } else if (r && free_spot && !fence_gate && !r->closed && on_wall != fence) {
        draw.stretch(middle ? r->points[size_t(fence_point)] : before_first ? r->points.front() : r->points.back(), mouse, r->height);
    }
    if (fence_gate && stretch >= 0 && free_spot) draw.circle(mouse, 11, PREVIEW, 2.5f);
    for (const Fence& f : edits.fences()) {
        const bool mine = f.name == fence;
        if (f.kind == "cable")  // a stretch whose wire passes too low over a hill: red
            for (size_t i = 0; i + 1 < f.points.size(); i++) {
                float x0, y0, x1, y1;
                if (edits.wire_low(f.points[i], f.points[i + 1], f.height) && draw.at(f.points[i].x, f.points[i].z, 0.3, x0, y0) && draw.at(f.points[i + 1].x, f.points[i + 1].z, 0.3, x1, y1))
                    draw.line(x0, y0, x1, y1, NO, 3);
            }
        for (size_t i = 0; i < f.points.size(); i++) {
            const bool chosen = mine && int(i) == fence_point, lit = hover_fence == f.name && fence_hover == int(i);
            const bool cable = f.kind == "cable";
            draw.mark(chosen && fence_drag && hit ? mouse : f.points[i], cable, chosen ? 7.0f : mine ? 5.0f : 4.0f, chosen || lit ? CHOSEN : cable ? CABLE_POINT : WALL_POINT, lit ? 3.5f : 2.0f);
        }
        for (size_t i = 0; i < f.gaps.size(); i++) {
            const bool lit = (mine && fence_gap == int(i)) || (hover_fence == f.name && gap_hover == int(i));
            draw.circle(middle_of(f, f.gaps[i]), lit ? 9.0f : 7.0f, lit ? CHOSEN : GAP, lit ? 3.5f : 2.0f);
        }
    }
}
