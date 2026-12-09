// The editor's road tool: points and handles of the roads under the mouse become road_* commands.
#include "editor.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

std::string two(float a, float b) {
    char s[64];
    std::snprintf(s, sizeof s, "%.2f %.2f", a, b);
    return s;
}

}  // namespace

void Editor::road_input(const World& w, const Controls& c, const float from[3], const float dir[3], float eye_distance,
                        std::vector<std::string>& out) {
    road_hit = false;
    if (!road_tool || !w.terrain.enabled) {
        road_drag = 0;
        return;
    }
    road_hit = ground_hit(w, from, dir, road_at);
    const Road* r = edits.road(road);
    if (r && (road_point < 0 || road_point >= int(r->points.size()))) road_point = int(r->points.size()) - 1;
    if (c.erase && r && road_point >= 0) out.push_back("road_erase " + road + " " + std::to_string(road_point));
    if (c.mouse_left_down && road_hit) {
        press_x = c.mouse_x, press_y = c.mouse_y;
        const float reach = std::max(0.6f, eye_distance * 0.02f);
        auto near = [&](double x, double z) { return std::hypot(x - road_at[0], z - road_at[2]) < reach; };
        if (r && road_point >= 0) {  // a handle of the chosen point (out: 2, in: 3)
            const RoadPoint& p = r->points[size_t(road_point)];
            double hx, hz;
            road_handle(*r, size_t(road_point), hx, hz);
            if (near(p.x + hx, p.z + hz)) road_drag = 2;
            else if (near(p.x - hx, p.z - hz)) road_drag = 3;
            if (road_drag) return;
        }
        for (const Road& o : edits.roads())  // a point of any road: it becomes the chosen one
            for (size_t i = 0; i < o.points.size(); i++)
                if (near(o.points[i].x, o.points[i].z)) {
                    road = o.name, road_point = int(i), road_drag = 1;
                    return;
                }
        float at[3] = {road_at[0], road_at[1], road_at[2]};
        snap(at);
        if (r) out.push_back("road_add " + road + " " + two(at[0], at[2]));
        else {
            char b[96];
            std::snprintf(b, sizeof b, "road_new %s %.2f %.2f %.2f", road_kind.c_str(), road_width, at[0], at[2]);
            out.push_back(b);
        }
    }
    if (road_drag && !c.mouse_left) {  // let go: the point or the handle lands there
        const bool moved = std::fabs(c.mouse_x - press_x) + std::fabs(c.mouse_y - press_y) > 4;
        r = edits.road(road);
        if (moved && road_hit && r && road_point >= 0 && road_point < int(r->points.size())) {
            const RoadPoint& p = r->points[size_t(road_point)];
            float at[3] = {road_at[0], road_at[1], road_at[2]};
            if (road_drag == 1) snap(at), out.push_back("road_move " + road + " " + std::to_string(road_point) + " " + two(at[0], at[2]));
            const float sign = road_drag == 2 ? 1.0f : -1.0f;
            if (road_drag > 1)
                out.push_back("road_handle " + road + " " + std::to_string(road_point) + " " +
                              two(sign * float(road_at[0] - p.x), sign * float(road_at[2] - p.z)));
        }
        road_drag = 0;
    }
}

void Editor::road_markers(const World& w, int cube_mesh, std::vector<DrawItem>& scene) const {
    if (!on || !road_tool || !w.terrain.enabled) return;
    auto marker = [&](double x, double z, float size, const float color[3]) {
        DrawItem d;
        d.mesh = cube_mesh;
        const float at[3] = {float(x), float(terrain_height(w.terrain, x, z)) + 0.3f, float(z)}, none[4] = {0, 0, 0, 1};
        d.model = Mat4::object(at, none, size);
        std::copy(color, color + 3, d.color);
        d.glow = 1;
        scene.push_back(d);
    };
    const float orange[3] = {1, 0.55f, 0.1f}, yellow[3] = {1, 0.85f, 0.1f}, white[3] = {0.95f, 0.95f, 0.95f}, cyan[3] = {0.2f, 0.9f, 1};
    for (const Road& r : edits.roads())
        for (size_t i = 0; i < r.points.size(); i++) {
            const bool chosen = r.name == road && int(i) == road_point;
            marker(r.points[i].x, r.points[i].z, chosen ? 0.35f : r.name == road ? 0.25f : 0.15f, chosen ? yellow : orange);
            if (!chosen) continue;
            double hx, hz;
            road_handle(r, i, hx, hz);
            for (int k = 1; k <= 4; k++) {  // the handle line both ways, dotted, and its ends
                const double t = k / 4.0;
                marker(r.points[i].x + hx * t, r.points[i].z + hz * t, k == 4 ? 0.2f : 0.06f, white);
                marker(r.points[i].x - hx * t, r.points[i].z - hz * t, k == 4 ? 0.2f : 0.06f, white);
            }
        }
    if (road_drag && road_hit) marker(road_at[0], road_at[2], 0.2f, cyan);  // where it will land
}
