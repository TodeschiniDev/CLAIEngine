// The editor's gizmo: arrows move along one axis, the ring turns; picked in screen pixels.
#include "editor.h"
#include "support.h"
#include <cmath>

namespace {

// Presses at the screen point of 'a', drags to the screen point of 'b', lets go: the commands that came out.
std::vector<std::string> drag(Editor& e, World& w, View& v, const float a[3], const float b[3]) {
    float ax, ay, bx, by;
    v.to_screen(a, 640, 400, ax, ay), v.to_screen(b, 640, 400, bx, by);
    Controls c;
    c.mouse_x = ax, c.mouse_y = ay;
    e.input(w, v, c, 0.01f, 640, 400);  // hover first (as the mouse arrives)
    c.mouse_left_down = c.mouse_left = true;
    e.input(w, v, c, 0.01f, 640, 400);
    c.mouse_left_down = false, c.mouse_x = bx, c.mouse_y = by;
    e.input(w, v, c, 0.01f, 640, 400);
    c.mouse_left = false, c.mouse_left_up = true;
    return e.input(w, v, c, 0.01f, 640, 400);
}

}  // namespace

void tests_gizmo() {
    test("gizmo: ponto na tela e raio pelo pixel batem", [] {
        View v;
        float from[3], dir[3], x = 0, y = 0;
        v.ray(100, 50, 640, 400, from, dir);
        const float p[3] = {from[0] + dir[0] * 10, from[1] + dir[1] * 10, from[2] + dir[2] * 10};
        check(v.to_screen(p, 640, 400, x, y) && std::fabs(x - 100) < 0.05f && std::fabs(y - 50) < 0.05f, num(x) + " " + num(y));
    });
    test("gizmo: seta vermelha move em x pela grade, anel gira, clique na seta nao escolhe outra peca", [] {
        Game j;
        j.scripts.run_text("ground {}\narchetype { name = \"rock\", visual = \"rock.glb\" }", "level.lua", j.world);
        Editor e;
        e.run("place rock 0 0 0 0 1 1 1", j.world);
        View v;
        v.target[0] = 0, v.target[1] = 0.5f, v.target[2] = 0;
        float eye[3];
        v.eye(eye);
        const float size = 0.18f * std::hypot(eye[0], eye[1], eye[2]);
        const float a[3] = {0.5f * size, 0, 0}, b[3] = {0.5f * size + 4.2f, 0, 0};
        std::vector<std::string> out = drag(e, j.world, v, a, b);
        check(!out.empty() && out.back() == "move placed_1 4.00 0.00 0.00", out.empty() ? "nada" : out.back());
        e.run(out.back(), j.world);
        check(e.selected == "placed_1", "continua escolhida");
        const float r = 0.75f * size, s = 0.7071f;
        const float c[3] = {4 + r * s, 0, r * s}, d[3] = {4 - r * s, 0, r * s};  // 45 degrees -> 135 degrees
        out = drag(e, j.world, v, c, d);
        check(!out.empty() && out.back() == "turn placed_1 -90.00", out.empty() ? "nada" : out.back());
    });
}
