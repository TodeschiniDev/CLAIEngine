// The Colocar tool without a window: the piece in the hand, where it lands, and the camera on opening the editor.
#include "editor.h"
#include "support.h"
#include <cmath>

void tests_placing() {
    test("editor: colocar com previa no mouse, girada na mao, no chao e em cima de outra peca", [] {
        Game j;
        j.scripts.run_text("ground {}\narchetype { name = \"rock\", visual = \"rock.glb\" }", "level.lua", j.world);
        Editor e;
        e.run("place rock 2 0 0 0 2 1 2", j.world);  // a block 2 m tall, x 0 to 4
        e.use_tool(Editor::Tool::place), e.place_archetype = "rock";
        View v;
        v.target[0] = 2, v.target[1] = 2, v.target[2] = 0, v.tilt = 1.2f, v.distance = 20;  // the middle of the picture: on top of it
        Controls c;
        c.mouse_x = 320, c.mouse_y = 200;
        check(e.input(j.world, v, c, 0, 640, 400).empty() && e.ghost, "a previa aparece sem clicar");
        check(std::fabs(e.ghost_at[1] - 2) < 0.02f && e.ghost_at[0] == 2, "em cima: y " + num(e.ghost_at[1]));
        e.centered = [](const std::string&) { return true; };  // a prop: exactly under the mouse over a piece
        v.target[0] = 2.7f;
        e.input(j.world, v, c, 0, 640, 400);
        check(std::fabs(e.ghost_at[0] - 2.7f) < 0.05f, "objeto solto fora da grade: x " + num(e.ghost_at[0]));
        v.target[0] = 12, v.target[1] = 0;
        c.rotate_left = c.mouse_left = c.mouse_left_down = true;
        check(e.input(j.world, v, c, 0, 640, 400).empty() && e.holding, "apertou: segura, ainda nao poe");
        c = {}, c.mouse_x = 320, c.mouse_y = 200;
        const auto out = e.input(j.world, v, c, 0, 640, 400);  // let go without moving: as it was turned
        check(out.size() == 1 && out[0].rfind("place rock 12.00 0.00 0.00 90.00", 0) == 0, out.empty() ? "nada" : out[0]);
        e.run(out[0], j.world);
        check(e.edits.placed().size() == 2 && e.edits.placed().back().yaw == 90 && e.placing(), "girada, e continua na mao");
        c = {}, c.mouse_x = 320, c.mouse_y = 200, c.mouse_left = c.mouse_left_down = true;  // held and dragged to the right: turns
        e.input(j.world, v, c, 0, 640, 400);
        c.mouse_left_down = false, c.mouse_x = 480;
        e.input(j.world, v, c, 0, 640, 400);
        c.mouse_left = false;
        const auto turned = e.input(j.world, v, c, 0, 640, 400);
        check(turned.size() == 1 && turned[0].rfind("place rock ", 0) == 0 && e.place_yaw != 90, turned.empty() ? "nada" : turned[0]);
        c = {};
        c.toggle_pause = true;
        e.input(j.world, v, c, 0, 640, 400);
        check(!e.placing() && !e.ghost, "Esc solta a peca");
        e.use_tool(Editor::Tool::pick);
        c = {};
        c.mouse_x = 320, c.mouse_y = 200, c.mouse_left = c.mouse_left_down = true;
        v.target[0] = 2, v.target[1] = 2;
        e.input(j.world, v, c, 0, 640, 400);
        check(e.selected == "placed_1", "escolheu " + e.selected);
    });
    test("editor: abre com a camera longe e do alto", [] {
        View v;
        v.distance = 3, v.tilt = 0.1f;
        Editor().open_view(v);
        check(v.distance >= 15 && v.tilt >= 0.5f, num(v.distance));
    });
}
