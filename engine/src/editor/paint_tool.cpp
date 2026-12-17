// The Pintar tool: the sides a click would paint light up (one side of a wall, one block, or the inside of a building).
#include "editor.h"
#include <cmath>
#include <cstdio>

// The side of a block the mouse points at. False: not a block placed by the editor (models keep their own colors).
bool Editor::block_side(const World& w, const float from[3], const float dir[3], std::string& piece, int& side) const {
    const Vector3 a{from[0], from[1], from[2]}, b{a.x + dir[0] * 600.0, a.y + dir[1] * 600.0, a.z + dir[2] * 600.0};
    Vector3 at;
    float n[3];
    uint32_t body = PhysicsWorld::NO_BODY;
    if (!w.physics.surface(a, b, at, n, body)) return false;
    for (const Object& o : w.state.objects) {
        if (o.body != body) continue;
        auto kind = w.archetypes.find(o.archetype);
        const Placement* p = edits.find(o.name);
        if (!p || o.shape != ShapeKind::box || kind == w.archetypes.end() || !kind->second.visual.empty() || kind->second.stairs) return false;
        const double c = std::cos(o.yaw), s = std::sin(o.yaw), x = c * n[0] - s * n[2], z = s * n[0] + c * n[2];
        piece = o.name;
        if (std::fabs(n[1]) > 0.7) side = n[1] > 0 ? 2 : 3;
        else side = std::fabs(x) > std::fabs(z) ? (x > 0 ? 0 : 1) : (z > 0 ? 4 : 5);
        return true;
    }
    return false;
}

void Editor::paint_input(const World& w, const Controls& c, const View& view, int width, int height, std::vector<std::string>& out) {
    if (!paint_tool || c.mouse_away || c.mouse_right) return;
    float from[3], dir[3];
    view.ray(c.mouse_x, c.mouse_y, width, height, from, dir);
    std::string piece;
    int side = 0;
    if (!block_side(w, from, dir, piece, side)) {
        if (c.mouse_left_down) message = "aponte para a parede de um bloco (os modelos prontos têm as próprias cores)";
        return;
    }
    const std::string& group = edits.find(piece)->group;
    const std::vector<std::string> building = edits.pieces_of(group);
    std::vector<Edits::Side> sides;
    if (paint_mode == 0) sides = edits.wall_side(piece, side);
    else if (paint_mode == 1) sides = {{piece, side}};
    else sides = edits.inside_of(building);
    for (const Edits::Side& s : sides) {
        const auto q = edits.corners(s);
        float x[4], y[4];
        bool seen = true;
        for (size_t i = 0; i < 4; i++) {
            const float p[3] = {float(q[i][0]), float(q[i][1]), float(q[i][2])};
            seen = view.to_screen(p, width, height, x[i], y[i]) && seen;
        }
        for (size_t i = 0; i < 4 && seen; i++) gizmo_lines.push_back({x[i], y[i], x[(i + 1) % 4], y[(i + 1) % 4], 0xFF28D7FF, 2});
    }
    if (!c.mouse_left_down) return;
    char color[16] = "none";
    if (!paint_remove) std::snprintf(color, sizeof color, "%02x%02x%02x", int(std::lround(paint_color[0] * 255)), int(std::lround(paint_color[1] * 255)), int(std::lround(paint_color[2] * 255)));
    if (paint_mode == 2 && group.empty()) message = "esta peça não faz parte de um prédio: junte as peças antes (Agrupar)";
    else if (paint_mode == 2) out.push_back("paint_inside " + edits.set_text(building) + " " + color);
    else out.push_back("paint " + piece + " " + std::to_string(side) + " " + color + (paint_mode == 1 ? " block" : ""));
}
