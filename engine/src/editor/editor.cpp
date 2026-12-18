#include "editor.h"
#include "collision_mesh.h"
#include "fence.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

namespace {

std::string fixed(float v) {
    char b[24];
    std::snprintf(b, sizeof b, "%.2f", v);
    return b;
}

}  // namespace

// Remaking the map of paths: only its 128 m pieces that changed, ~1.5 s each, side by side: not at each piece (the match stands still meanwhile).
std::string Editor::refresh_paths(World& w) {
    if (!paths_stale) return "";
    paths_stale = false;
    try {
        build_navigation(w);
    } catch (const std::exception& e) {
        return " (mapa de caminhos: " + std::string(e.what()) + ")";
    }
    return "";
}

void Editor::toggle(World& w) {
    on = !on;
    if (!on) message = refresh_paths(w);
    dragging = false;
    if (on && !loaded) edits.load(w), loaded = true;
    if (on) {
        catalog.clear();
        for (const auto& [name, pieces] : w.buildings) catalog.push_back("building/" + name);
        for (const auto& [name, a] : w.archetypes)
            if (a.animations.empty() && name.find('/') == std::string::npos) catalog.push_back(name);  // still things
        for (const auto& [name, kit] : w.kits) {
            std::error_code e;
            std::vector<std::string> pieces;
            for (const auto& f : std::filesystem::directory_iterator(assets + "/" + kit.folder, e))
                if (f.path().extension() == ".fbx") pieces.push_back(name + "/" + f.path().stem().string());
            std::sort(pieces.begin(), pieces.end());
            catalog.insert(catalog.end(), pieces.begin(), pieces.end());
        }
    }
    if (on) message.clear();
    just_opened = on;
    ghost = player_pick = false;
}

bool Editor::ground_hit(const World& w, const float from[3], const float dir[3], float out[3]) {
    if (!w.terrain.enabled) {  // plane y = 0
        if (dir[1] > -1e-4f) return false;
        const float t = -from[1] / dir[1];
        for (int i = 0; i < 3; i++) out[i] = from[i] + dir[i] * t;
        return true;
    }
    // March along the ray until it goes under the ground, then halve the last step a few times.
    float before = 0, step = 0.5f;
    for (float t = 0.5f; t < 600; t += step) {
        const float x = from[0] + dir[0] * t, y = from[1] + dir[1] * t, z = from[2] + dir[2] * t;
        if (y < float(terrain_height(w.terrain, x, z))) {
            float a = before, b = t;
            for (int k = 0; k < 12; k++) {
                const float m = (a + b) / 2;
                const float mx = from[0] + dir[0] * m, mz = from[2] + dir[2] * m;
                (from[1] + dir[1] * m < float(terrain_height(w.terrain, mx, mz)) ? b : a) = m;
            }
            out[0] = from[0] + dir[0] * b, out[2] = from[2] + dir[2] * b;
            out[1] = float(terrain_height(w.terrain, out[0], out[2]));
            return true;
        }
        before = t;
        step = std::min(4.0f, step * 1.1f);
    }
    return false;
}

std::vector<std::string> Editor::input(const World& w, View& view, const Controls& real, float dt, int width, int height) {
    std::vector<std::string> out;
    if (width <= 0 || height <= 0) return out;
    Controls c = pretended(real, width, height);
    loose = c.free;
    if (just_opened) open_view(view), just_opened = false;
    // Flying camera (as in Unity). Right button held: looks around (the eye stays, what it looks at turns), and
    // Q / E go straight down / up. W/S go where it looks (up and down too), A/D to the sides; faster when far,
    // and with Shift. Wheel: how far the eye is from the point it turns around.
    if (frame_selected && many()) {
        const Edits::Bounds b = edits.bounds(chosen);
        set_middle(view.target), view.distance = std::max(8.0f, float(std::max(b.x1 - b.x0, b.z1 - b.z0)) * 1.6f);
    } else if (const Placement* p = frame_selected ? edits.find(selected) : nullptr)  // F: look at it from where we look now
        view.target[0] = float(p->x), view.target[1] = float(p->y + p->box[1]), view.target[2] = float(p->z),
        view.distance = std::max(6.0f, float(std::max({p->box[0], p->box[1], p->box[2]})) * 4);
    frame_selected = false;
    float eye[3];
    view.eye(eye);
    if (c.mouse_right) {
        view.yaw -= c.mouse_dx * 0.005f;
        view.tilt = std::clamp(view.tilt + c.mouse_dy * 0.005f, -1.45f, 1.45f);
    }
    view.distance = std::clamp(view.distance * std::pow(0.88f, c.wheel), 1.5f, 300.0f);
    // Looking direction (eye -> target) and the side, flat on the ground.
    const float ct = std::cos(view.tilt), ahead_dir[3] = {-ct * std::sin(view.yaw), -std::sin(view.tilt), -ct * std::cos(view.yaw)};
    const float right_dir[3] = {std::cos(view.yaw), 0, -std::sin(view.yaw)};
    const PlayerInput& keys = c.player[0];
    const float speed = (4 + view.distance) * dt * (c.fast ? 3.0f : 1.0f);
    const float ahead = float(keys.forward) - float(keys.backward), side = c.ctrl ? 0.0f : float(keys.right) - float(keys.left);
    const float up = c.mouse_right ? float(c.turn_right) - float(c.turn_left) : 0.0f;
    for (int i = 0; i < 3; i++) eye[i] += (ahead_dir[i] * ahead + right_dir[i] * side) * speed;
    eye[1] += up * speed;
    const float ground = w.terrain.enabled ? float(terrain_height(w.terrain, eye[0], eye[2])) : 0;
    eye[1] = std::clamp(eye[1], ground + 0.3f, ground + 800);  // never under the ground
    for (int i = 0; i < 3; i++) view.target[i] = eye[i] + ahead_dir[i] * view.distance;

    float from[3], dir[3];
    view.ray(float(width) / 2, float(height) / 2, width, height, from, dir);
    center_hit = ground_hit(w, from, dir, center);
    if (center_hit) snap(center);
    if (c.grid_toggle) grid = !grid, message = grid ? "grade ligada (G desliga)" : "grade desligada (G liga)";
    view.ray(c.mouse_x, c.mouse_y, width, height, from, dir);
    inspect_click(w, c, from, dir);
    brush_input(w, c, dt, from, dir, out);
    picture_width = width, picture_height = height;
    place_input(w, c, from, dir, out);
    const bool on_gizmo = gizmo_input(view, c, width, height, out);
    road_input(w, c, view, width, height, out);
    patrol_input(w, c, view, width, height, out);
    invade_input(w, c, view, width, height, out);
    fence_input(w, c, view, width, height, out);
    paint_input(w, c, view, width, height, out);
    const bool took = player_input(w, c, from, dir, out);  // "Posicao inicial" armed: this click is its
    // a brush or the road tool: the left button is theirs
    pick_input(w, c, dt, from, dir, brush == none && !road_tool && !patrol_tool && !paint_tool && !fence_tool && !invade_tool && !on_gizmo && !took && !placing(), out);
    if (frame_drag) frame_pieces(w, view, c, width, height);
    if (c.bring && !c.mouse_away && tool() == Tool::pick && !dragging && !set_drag) bring(w, from, dir, out);
    if (c.settle && tool() == Tool::pick && !dragging && !set_drag) settle(w, out);
    if (many()) set_lines(view, width, height);
    if (const Placement* p = road_tool || patrol_tool || paint_tool || fence_tool || invade_tool || placing() || set_keys(w, c, out) ? nullptr : edits.find(selected)) {
        if (!c.mouse_right && (c.rotate_left || c.rotate_right)) {
            const float step = grid ? 90.0f : 15.0f, yaw = float(p->yaw) + (c.rotate_left ? step : -step);
            out.push_back("turn " + selected + " " + fixed(std::round(yaw / step) * step));
        }
        if (c.raise || c.lower) {
            const float step = grid ? floor_step : 0.25f;
            out.push_back("move " + selected + " " + fixed(float(p->x)) + " " + fixed(float(p->y) + (c.raise ? step : -step)) + " " +
                          fixed(float(p->z)));
        }
        if (c.erase) out.push_back("delete " + selected);
        if (c.duplicate && grid) {  // right after the piece, along its own width (a wall goes on)
            const float yaw = float(p->yaw) * 3.14159265f / 180, width = std::max(grid_step, std::ceil(float(p->box[0]) * 2 / grid_step - 0.01f) * grid_step);
            out.push_back("copy " + selected + " " + fixed(std::cos(yaw) * width) + " " + fixed(-std::sin(yaw) * width));
        } else if (c.duplicate) {
            out.push_back("copy " + selected);
        }
    }
    if (c.undo) out.push_back("undo");
    if (c.redo) out.push_back("redo");
    return out;
}

EditResult Editor::run(const std::string& command, World& w) {
    if (!loaded) edits.load(w), loaded = true;
    if (const std::string said = show_command(command); !said.empty()) {  // only what is on screen
        EditResult t;
        t.ok = true, t.message = said;
        return t;
    }
    if (command.rfind("version_", 0) == 0 && command.rfind("version_load ", 0) != 0) return version_command(command, w);  // versions.cpp
    if (command == "player_here" || command == "player_reset" || command.rfind("player_at ", 0) == 0) return player_command(command, w);
    if (command.rfind("tune", 0) == 0 || command.rfind("inspect", 0) == 0) return tune_command(command, w);  // editor_tuning.cpp
    edits.ground = [&w](double x, double z) { return w.terrain.enabled ? terrain_height(w.terrain, x, z) : 0.0; };  // power lines' rules
    std::map<std::string, Placement> before;  // nothing loose floats after it (resting.cpp)
    for (const Placement& p : edits.placed()) before[p.name] = p;
    EditResult r = command.rfind("version_load ", 0) == 0 ? version_command(command, w) : base_slot_command(command) ? bases_command(command, w) : edits.run(command);
    message = r.ok && command != "undo" && command != "redo" && command[0] != 'v' && !base_slot_command(command) && command.rfind("renew", 0) != 0 ? "" : r.message;  // what went right shows by itself
    if (r.ok && !r.archetype.empty()) {
        auto a = w.archetypes.find(r.archetype);
        if (a != w.archetypes.end()) adjust_archetype(a->second, r.field, r.values);
    }
    if (r.objects) apply_placements(w, edits.placed());
    if (!r.terrain.empty()) w.terrain.layer = edits.layer(), refresh_chunks(w, r.terrain);
    if (r.ok && (r.objects || !r.terrain.empty())) rest_loose(w, before, command);
    if (r.roads || (!r.terrain.empty() && !w.roads.empty())) set_roads(w, edits.roads());  // roads sit on the ground
    if (r.fences || ((r.roads || !r.terrain.empty() || r.objects) && !w.fences.empty())) set_fences(w, edits.fences());  // they follow the ground (and power points)
    if (r.fences) fence = r.fence, fence_point = r.fence_point, fence_gap = r.fence_gap;
    if (r.roads) road = r.road, road_point = r.road_point;
    if ((r.objects || r.roads || r.fences || !r.terrain.empty()) && w.nav_config.enabled) {  // the soldiers' paths follow the pieces
        paths_stale = true;
        if (!on) r.message += refresh_paths(w);
    }
    if (r.patrols) w.patrols = edits.patrols(), sync_patrol_soldiers(w), patrol = r.patrol, patrol_point = r.patrol_point;
    if (!r.placed.empty()) choose(r.placed, true);
    if (!r.set.empty()) choose_set(r.set);
    if (!edits.find(selected)) selected.clear();
    std::erase_if(chosen, [&](const std::string& n) { return !edits.find(n); });
    if (chosen.size() == 1) choose(chosen[0], true);
    if (selected.empty()) chosen.clear();  // still inside the building, if it was
    return r;
}

void Editor::snap(float p[3]) const {
    if (!grid) return;
    p[0] = std::round(p[0] / grid_step) * grid_step, p[2] = std::round(p[2] / grid_step) * grid_step;
    p[1] = std::floor(p[1] / 0.25f + 0.001f) * 0.25f;
}

namespace {

// The collision boxes of a placed piece, as thin glowing sticks along their edges.
void collision_lines(const World& w, const std::string& name, int cube_mesh, std::vector<DrawItem>& scene) {
    const Object* o = nullptr;
    for (const Object& x : w.state.objects)
        if (x.name == name) o = &x;
    if (!o) return;
    auto c = w.collisions.find(o->archetype);
    auto a = w.archetypes.find(o->archetype);
    if (c == w.collisions.end() || !c->second || a == w.archetypes.end()) return;
    const Vector3 at = w.physics.position(o->body);
    const float scale = float(a->second.scale), cy = float(std::cos(o->yaw)), sy = float(std::sin(o->yaw));
    // Model space (around the pivot) -> world: scaled, the body is half its height above the pivot, turned.
    auto world_of = [&](float x, float y, float z, float out[3]) {
        x *= scale, y = y * scale - float(o->half_height), z *= scale;
        out[0] = float(at.x) + cy * x + sy * z, out[1] = float(at.y) + y, out[2] = float(at.z) - sy * x + cy * z;
    };
    const std::vector<float>& b = c->second->boxes;
    const float thick = 0.02f, green[3] = {0.2f, 1, 0.35f};
    for (size_t i = 0; i + 5 < b.size(); i += 6)
        for (int axis = 0; axis < 3; axis++)
            for (int corner = 0; corner < 4; corner++) {  // the 4 edges along this axis
                const int u = (axis + 1) % 3, v = (axis + 2) % 3;
                float p[3] = {b[i], b[i + 1], b[i + 2]};
                p[u] += (corner & 1 ? 1 : -1) * b[i + 3 + u], p[v] += (corner & 2 ? 1 : -1) * b[i + 3 + v];
                float mid[3];
                world_of(p[0], p[1], p[2], mid);
                // Along the edge, and two directions across it (all in the world, after the turn).
                const float along[3][3] = {{cy, 0, -sy}, {0, 1, 0}, {sy, 0, cy}};
                const float* d = along[axis];
                const float* s1 = axis == 1 ? along[0] : along[1];
                const float* s2 = axis == 1 ? along[2] : along[axis == 0 ? 2 : 0];
                const float half = b[i + 3 + axis] * scale + thick;
                DrawItem item;
                item.mesh = cube_mesh;
                for (int k = 0; k < 3; k++)
                    item.model.m[k] = d[k] * half, item.model.m[4 + k] = s1[k] * thick, item.model.m[8 + k] = s2[k] * thick,
                    item.model.m[12 + k] = mid[k];
                item.model.m[3] = item.model.m[7] = item.model.m[11] = 0, item.model.m[15] = 1;
                std::copy(green, green + 3, item.color);
                item.glow = 1;
                scene.push_back(item);
            }
}

}  // namespace

void Editor::markers(const World& w, int cube_mesh, std::vector<DrawItem>& scene) const {
    if (moved.on) show_moved(w, scene);
    if (on && !placing() && !many() && (tool() == Tool::pick || tool() == Tool::place)) collision_lines(w, selected, cube_mesh, scene);
    auto marker = [&](float x, float y, float z, float size, const float color[3]) {
        DrawItem d;
        d.mesh = cube_mesh;
        const float at[3] = {x, y, z}, none[4] = {0, 0, 0, 1};
        d.model = Mat4::object(at, none, size);
        std::copy(color, color + 3, d.color);
        d.glow = 1;
        scene.push_back(d);
    };
    const float yellow[3] = {1, 0.85f, 0.1f}, cyan[3] = {0.2f, 0.9f, 1};
    if (dragging && drag_hit) marker(drag_at[0], drag_at[1] + 0.1f, drag_at[2], 0.2f, cyan);  // where it will land
    if (gizmo_drag) marker(gizmo_now[0], gizmo_now[1] + 0.1f, gizmo_now[2], 0.2f, cyan);  // the gizmo: where it will go
    const float* start = player_pick && start_hit ? start_at : player_moved && !player_pick ? player_at.data() : nullptr;
    if (on && start)  // the flag of the starting place
        for (int i = 0; i < 12; i++)
            marker(start[0] + (i > 8 ? 0.16f * float(i - 8) : 0), start[1] + 0.22f * float(std::min(i, 8)) + 0.1f, start[2], 0.07f, i > 8 ? yellow : cyan);
    if (on && brush != none && brush_hit)  // the brush's edge, on the ground
        for (int i = 0; i < 32; i++) {
            const float a = float(i) * 6.2831853f / 32, x = brush_at[0] + brush_radius * std::cos(a), z = brush_at[2] + brush_radius * std::sin(a);
            const float orange[3] = {1, 0.55f, 0.1f};
            marker(x, (w.terrain.enabled ? float(terrain_height(w.terrain, x, z)) : 0) + 0.05f, z, 0.06f, orange);
        }
    if (on && grid && brush == none && (ghost || (dragging && drag_hit))) {  // the grid points around, flat on the ground
        const float* at = ghost ? ghost_at : drag_at;
        const float white[3] = {0.9f, 0.9f, 0.9f};
        for (int i = -3; i <= 3; i++)
            for (int k = -3; k <= 3; k++)
                if (i || k) {
                    const float x = at[0] + float(i) * grid_step, z = at[2] + float(k) * grid_step;
                    marker(x, (w.terrain.enabled ? float(terrain_height(w.terrain, x, z)) : 0) + 0.03f, z, 0.04f, white);
                }
    }
}
