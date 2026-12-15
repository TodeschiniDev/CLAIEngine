// Where a new or dragged road point lands, first that holds: on a road point (blue ring), on another road's
// middle (a clean T, blue cross), at a round angle from the point before it (15-degree steps, whole meters,
// dashed guide), or on the grid. Alt held: exactly under the mouse. Beside the mouse: length, turn and slope.
#include "editor.h"
#include "terrain.h"
#include <cmath>
#include <cstdio>

namespace {

constexpr uint32_t GUIDE = 0xffffdc3c;  // light blue (0xAABBGGRR)
constexpr float POINT_PX = 14;          // a road point this close on the screen catches the point
constexpr double STEP = 15, PULL = 3;   // round angles every 15 degrees; caught within 3 degrees
constexpr double PI = 3.14159265358979;

}  // namespace

void Editor::road_snap(const World& w, const View& view, int width, int height, const Controls& c, int anchor, int back, int self, float at[3]) {
    const Road* r = edits.road(road);
    auto screen = [&](double x, double z, float& sx, float& sy) {
        const float p[3] = {float(x), float(terrain_height(w.terrain, x, z)) + 0.3f, float(z)};
        return view.to_screen(p, width, height, sx, sy);
    };
    auto ring = [&](float x, float y) {
        for (int i = 0; i < 16; i++) {
            const float a = float(i) * 0.3927f, b = float(i + 1) * 0.3927f;
            gizmo_lines.push_back({x + 11 * std::cos(a), y + 11 * std::sin(a), x + 11 * std::cos(b), y + 11 * std::sin(b), GUIDE, 2.5f});
        }
    };
    const RoadPoint* from = r && anchor >= 0 && anchor < int(r->points.size()) ? &r->points[size_t(anchor)] : nullptr;
    bool caught = c.free;
    for (const Road& each : edits.roads())  // 1. a point of a road (not the one being dragged)
        for (size_t i = 0; i < each.points.size() && !caught; i++) {
            float sx, sy, mx, my;
            if ((each.name == road && int(i) == self) || !screen(each.points[i].x, each.points[i].z, sx, sy) || !screen(at[0], at[2], mx, my)) continue;
            if (std::hypot(sx - mx, sy - my) < POINT_PX) at[0] = float(each.points[i].x), at[2] = float(each.points[i].z), caught = true, ring(sx, sy);
        }
    for (const Road& each : edits.roads()) {  // 2. the middle of another road
        double d = 0, px = 0, pz = 0;
        if (caught || each.name == road || each.points.size() < 2) continue;
        road_piece_near(each, at[0], at[2], d, &px, &pz);
        if (float sx, sy; d <= each.width / 2 && screen(px, pz, sx, sy)) {
            at[0] = float(px), at[2] = float(pz), caught = true;
            gizmo_lines.push_back({sx - 9, sy - 9, sx + 9, sy + 9, GUIDE, 2.5f}), gizmo_lines.push_back({sx - 9, sy + 9, sx + 9, sy - 9, GUIDE, 2.5f});
        }
    }
    if (!caught && from) {  // 3. a round angle from the point before, the length in whole meters
        const RoadPoint* before = back >= 0 && back < int(r->points.size()) ? &r->points[size_t(back)] : nullptr;
        const double ref = before ? std::atan2(from->z - before->z, from->x - before->x) : 0;
        const double angle = std::atan2(at[2] - from->z, at[0] - from->x), length = std::hypot(at[0] - from->x, at[2] - from->z);
        double turn = std::remainder((angle - ref) * 180 / PI, 360.0);
        const double round = std::round(turn / STEP) * STEP;
        if (length >= 1 && std::fabs(turn - round) <= PULL) {
            const double a = ref + round * PI / 180, len = std::round(length);
            at[0] = float(from->x + std::cos(a) * len), at[2] = float(from->z + std::sin(a) * len), caught = true;
            for (int k = 0; k < 24; k += 2) {  // the guide: dashed, from the point before to well past the mouse
                float x0, y0, x1, y1;
                if (screen(from->x + std::cos(a) * len * k / 16, from->z + std::sin(a) * len * k / 16, x0, y0) &&
                    screen(from->x + std::cos(a) * len * (k + 1) / 16, from->z + std::sin(a) * len * (k + 1) / 16, x1, y1))
                    gizmo_lines.push_back({x0, y0, x1, y1, GUIDE, 1.5f});
            }
        }
    }
    if (!caught && !c.free) snap(at);  // 4. the grid (when on)
    at[1] = float(terrain_height(w.terrain, at[0], at[2]));
    if (!from) return;
    const double length = std::hypot(at[0] - from->x, at[2] - from->z);
    if (length < 0.5) return;
    double turn = 0;  // the numbers: how long, how much it turns from the piece before, how steep
    if (back >= 0 && back < int(r->points.size()))
        turn = std::remainder((std::atan2(at[2] - from->z, at[0] - from->x) - std::atan2(from->z - r->points[size_t(back)].z, from->x - r->points[size_t(back)].x)) * 180 / PI, 360.0);
    const double slope = (at[1] - terrain_height(w.terrain, from->x, from->z)) / length * 100;
    const double most = r ? road_climb(*r) : road_climb_of(road_kind);  // more than the road may climb: it cuts into the hill
    char text[128], over[40] = "";
    if (std::fabs(slope) > most) std::snprintf(over, sizeof over, "  (passa do máximo: %.0f%%)", most);
    std::snprintf(text, sizeof text, "%.0f m   curva %.0f°   %+.0f%%%s", length, std::fabs(turn), slope, over);
    if (float sx, sy; screen(at[0], at[2], sx, sy)) gizmo_labels.push_back({sx + 16, sy + 12, text});
}
