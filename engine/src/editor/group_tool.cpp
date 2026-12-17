// Choosing and moving with the mouse: one piece, or several at once (a building, what a rectangle or Shift
// gathered, or everything).
#include "editor.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <unordered_set>

namespace {

std::string fixed(float v) {
    char b[24];
    std::snprintf(b, sizeof b, "%.2f", v);
    return b;
}

constexpr float DOUBLE_CLICK = 0.35f;  // seconds
constexpr uint32_t YELLOW = 0xFF28C8FF;  // 0xAABBGGRR

}  // namespace

float Editor::ground_at(const World& w, float x, float z) { return w.terrain.enabled ? float(terrain_height(w.terrain, x, z)) : 0; }

void Editor::choose(const std::string& name, bool alone) {
    const Placement* p = edits.find(name);
    selected = p ? name : "", chosen.clear();
    if (!p || p->group != inside) inside.clear();
    if (p && alone) inside = p->group;
    if (p && !alone && !p->group.empty() && p->group != inside) chosen = edits.pieces_of(p->group);
    if (chosen.size() < 2) chosen.clear();
}

void Editor::choose_set(std::vector<std::string> names) {
    std::erase_if(names, [&](const std::string& n) { return !edits.find(n); });
    if (names.size() < 2) return choose(names.empty() ? "" : names[0], true);
    inside.clear(), chosen = std::move(names);
    if (std::find(chosen.begin(), chosen.end(), selected) == chosen.end()) selected = chosen[0];
}

std::string Editor::chosen_building() const {
    const Placement* p = many() && edits.set_text(chosen)[0] == '@' ? edits.find(selected) : nullptr;
    return p ? p->group : "";
}

void Editor::choose_all() {
    std::vector<std::string> names;
    for (const Placement& p : edits.placed()) names.push_back(p.name);
    use_tool(Tool::pick), choose_set(std::move(names));
}

void Editor::set_middle(float out[3]) const {  // the middle of their base
    const Edits::Bounds b = edits.bounds(chosen);
    out[0] = float(b.x0 + b.x1) / 2, out[1] = float(b.y0), out[2] = float(b.z0 + b.z1) / 2;
}

void Editor::pick_input(const World& w, const Controls& c, float dt, const float from[3], const float dir[3], bool free_click, std::vector<std::string>& out) {
    since_press += dt;
    if (c.select_all) choose_all();
    if (free_click && c.mouse_left_down) {
        const std::string hit = pick(w, from, dir);
        press_x = c.mouse_x, press_y = c.mouse_y, drag_hit = false;
        frame_drag = c.fast || hit.empty();  // a rectangle; with Shift, let go at once: this piece in or out
        frame_in = inside;
        const bool twice = !hit.empty() && hit == pressed && since_press < DOUBLE_CLICK;
        pressed = hit, since_press = 0;
        if (!c.fast) {
            if (twice) choose(hit, true);
            else if (!many() || std::find(chosen.begin(), chosen.end(), hit) == chosen.end()) choose(hit);
            set_drag = many() && ground_hit(w, from, dir, press_at);
            dragging = !many() && !selected.empty();
        }
    }
    const bool far = std::fabs(c.mouse_x - press_x) + std::fabs(c.mouse_y - press_y) > 4;
    const bool let_go = c.mouse_left_up || !c.mouse_left;
    if (set_drag) {
        float now[3], middle[3];
        if (far && ground_hit(w, from, dir, now)) {
            set_middle(middle);
            const float step = grid ? 0.5f : 0.05f;
            moved = {true, {std::round((now[0] - press_at[0]) / step) * step, 0, std::round((now[2] - press_at[2]) / step) * step}, 0, {middle[0], middle[1], middle[2]}};
            moved.by[1] = ground_at(w, middle[0] + moved.by[0], middle[2] + moved.by[2]) - ground_at(w, middle[0], middle[2]);  // the same over the ground
        }
        if (let_go) {
            if (moved.on && (moved.by[0] != 0 || moved.by[2] != 0))
                out.push_back("shift " + edits.set_text(chosen) + " " + fixed(moved.by[0]) + " " + fixed(moved.by[1]) + " " + fixed(moved.by[2]));
            set_drag = false;
        }
    }
    const Placement* p = dragging ? edits.find(selected) : nullptr;
    if (p && c.mouse_left && (drag_hit = land(w, from, dir, p->archetype, selected, drag_at)) && !loose) stick(w, p->archetype, float(p->yaw), p->box, selected, drag_at);
    if (p && far && drag_hit)
        moved = {true, {drag_at[0] - float(p->x), drag_at[1] - float(p->y), drag_at[2] - float(p->z)}, 0, {float(p->x), float(p->y), float(p->z)}};
    if (dragging && let_go) {
        if (far && drag_hit) out.push_back("move " + selected + " " + fixed(drag_at[0]) + " " + fixed(drag_at[1]) + " " + fixed(drag_at[2]));
        dragging = false;
    }
}

// One piece lands as a dragged one does; several go together, the middle of their base under the mouse and as high
// over the ground as they were.
void Editor::bring(const World& w, const float from[3], const float dir[3], std::vector<std::string>& out) {
    float at[3], middle[3];
    if (many()) {
        if (!ground_hit(w, from, dir, at)) return;
        set_middle(middle);
        const float step = grid ? 0.5f : 0.05f;
        const float dx = std::round((at[0] - middle[0]) / step) * step, dz = std::round((at[2] - middle[2]) / step) * step;
        const float dy = ground_at(w, middle[0] + dx, middle[2] + dz) - ground_at(w, middle[0], middle[2]);
        out.push_back("shift " + edits.set_text(chosen) + " " + fixed(dx) + " " + fixed(dy) + " " + fixed(dz));
    } else if (const Placement* p = edits.find(selected); p && land(w, from, dir, p->archetype, selected, at)) {
        if (!loose) stick(w, p->archetype, float(p->yaw), p->box, selected, at);
        out.push_back("move " + selected + " " + fixed(at[0]) + " " + fixed(at[1]) + " " + fixed(at[2]));
    }
}

// Dragging from where there is no piece, or with Shift (adds to what is chosen): the rectangle on screen; let go:
// what is in it (a building counts whole, unless we are inside one), or the piece clicked with Shift in or out.
void Editor::frame_pieces(const World& w, const View& view, const Controls& c, int width, int height) {
    const float x0 = std::min(press_x, c.mouse_x), x1 = std::max(press_x, c.mouse_x), y0 = std::min(press_y, c.mouse_y), y1 = std::max(press_y, c.mouse_y);
    const bool far = x1 - x0 + y1 - y0 > 4;
    if (c.mouse_left) {
        if (far)
            for (const Line& l : {Line{x0, y0, x1, y0, YELLOW, 2}, {x1, y0, x1, y1, YELLOW, 2}, {x1, y1, x0, y1, YELLOW, 2}, {x0, y1, x0, y0, YELLOW, 2}}) gizmo_lines.push_back(l);
        return;
    }
    frame_drag = false;
    if (far) inside = frame_in;
    std::vector<std::string> names = many() ? chosen : selected.empty() ? std::vector<std::string>{} : std::vector<std::string>{selected};
    auto has = [&](const std::string& n) { return std::find(names.begin(), names.end(), n) != names.end(); };
    auto with_building = [&](const Placement& p) { return p.group.empty() || p.group == inside ? std::vector<std::string>{p.name} : edits.pieces_of(p.group); };
    const std::string in = inside;
    if (!far) {
        const Placement* p = edits.find(pressed);
        if (!p) return;
        const bool out = has(p->name);
        for (const std::string& n : with_building(*p)) {
            if (out) std::erase(names, n);
            else if (!has(n)) names.push_back(n);
        }
    } else {
        for (const Placement& p : edits.placed()) {
            const float at[3] = {float(p.x), float(p.y + p.box[1]), float(p.z)};
            float x, y;
            if (!view.to_screen(at, width, height, x, y) || x < x0 || x > x1 || y < y0 || y > y1 || has(p.name)) continue;
            for (const std::string& n : with_building(p))
                if (!has(n)) names.push_back(n);
        }
    }
    choose_set(names);
    if (many()) inside = in;
    (void)w;
}

// Q/E, Page Up/Down, Delete and Ctrl+D on several. False: there is only one.
bool Editor::set_keys(const World& w, const Controls& c, std::vector<std::string>& out) {
    if (!many()) return false;
    const std::string who = edits.set_text(chosen);
    float m[3];
    set_middle(m);
    if (!c.mouse_right && (c.rotate_left || c.rotate_right))
        out.push_back("spin " + who + " " + fixed((grid ? 90.0f : 15.0f) * (c.rotate_left ? 1.0f : -1.0f)) + " " + fixed(m[0]) + " " + fixed(m[2]));
    if (c.raise || c.lower) out.push_back("shift " + who + " 0 " + (c.raise ? "0.25" : "-0.25") + " 0");
    if (c.erase) out.push_back("delete_set " + who);
    if (c.duplicate) out.push_back(copy_beside(w));
    return true;
}

std::string Editor::copy_beside(const World& w) const {
    const Edits::Bounds b = edits.bounds(chosen);
    float m[3];
    set_middle(m);
    const float dx = std::ceil(float(b.x1 - b.x0) + 2);
    return "copy_set " + edits.set_text(chosen) + " " + fixed(dx) + " " + fixed(ground_at(w, m[0] + dx, m[2]) - ground_at(w, m[0], m[2])) + " 0";
}

// The box around what is chosen, where it is being taken; and a thin one around each building or loose piece in it.
void Editor::set_lines(const View& view, int width, int height) {
    const float a = moved.on ? moved.turn * 3.14159265f / 180 : 0, ca = std::cos(a), sa = std::sin(a);
    auto box = [&](const Edits::Bounds& b, float thick) {
        float x[8], y[8];
        bool seen[8];
        for (int i = 0; i < 8; i++) {
            float at[3] = {float(i & 1 ? b.x1 : b.x0), float(i & 2 ? b.y1 : b.y0), float(i & 4 ? b.z1 : b.z0)};
            if (moved.on) {
                const float dx = at[0] - moved.middle[0], dz = at[2] - moved.middle[2];
                at[0] = moved.middle[0] + ca * dx + sa * dz + moved.by[0], at[1] += moved.by[1], at[2] = moved.middle[2] - sa * dx + ca * dz + moved.by[2];
            }
            seen[i] = view.to_screen(at, width, height, x[i], y[i]);
        }
        for (int i = 0; i < 8; i++)
            for (int bit : {1, 2, 4})
                if (const int k = i | bit; k != i && seen[i] && seen[k]) gizmo_lines.push_back({x[i], y[i], x[k], y[k], YELLOW, thick});
    };
    box(edits.bounds(chosen), 1.5f);
    std::map<std::string, std::vector<std::string>> units;  // a building, or a loose piece by its own name
    for (const std::string& n : chosen)
        if (const Placement* p = edits.find(n)) units[p->group.empty() || p->group == inside ? n : "@" + p->group].push_back(n);
    if (units.size() > 1 && units.size() <= 80)  // more than that is only a tangle of lines
        for (const auto& unit : units) box(edits.bounds(unit.second), 0.75f);
}

// What is being dragged is seen where it will land (the world itself changes when the mouse lets go).
void Editor::show_moved(const World& w, std::vector<DrawItem>& scene) const {
    const float half = moved.turn * 3.14159265f / 360, q[4] = {0, std::sin(half), 0, std::cos(half)}, none[4] = {0, 0, 0, 1};
    const float to[3] = {moved.middle[0] + moved.by[0], moved.middle[1] + moved.by[1], moved.middle[2] + moved.by[2]};
    const float back[3] = {-moved.middle[0], -moved.middle[1], -moved.middle[2]};
    const Mat4 by = Mat4::object(to, q, 1) * Mat4::object(back, none, 1);
    const std::unordered_set<std::string> set(chosen.begin(), chosen.end());
    std::vector<bool> goes(w.state.objects.size());
    for (size_t i = 0; i < goes.size(); i++) {
        const std::string& name = w.state.objects[i].name;
        goes[i] = many() ? set.count(name) > 0 : name == selected;
    }
    for (DrawItem& d : scene)
        if (d.object >= 0 && goes[size_t(d.object)]) d.model = by * d.model;
}
