// icon{}: a picture on the screen chosen by a value.
#include "support.h"
#include "scene.h"
#include "script.h"

void tests_hud() {
    test("icon{} escolhe a imagem pelo valor (0 a 1 em partes iguais); sem valor, nenhuma", [] {
        World m;
        Scripts sc;
        m.loading = true;
        sc.run_text("behavior('p', function(self) end)", "behaviors.lua", m);
        sc.run_text("character { name = 'p', position = {0, 5, 0}, behavior = 'p' }"
                    " icon { object = 'p', value = 'seen', images = { 'a.png', 'b.png', 'c.png' }, colors = { {1, 1, 1}, {1, 1, 0} },"
                    " x = 0.1, y = 0.5, size = 0.1 }", "level.lua", m);
        m.loading = false;
        check(build_overlay(m, 640, 400).pictures.empty(), "sem valor mostrou imagem");
        auto& v = m.state.objects[0].values;
        std::string got;
        for (double x : {0.0, 0.4, 0.99, 1.0}) {
            v["seen"].number = x;
            const Overlay o = build_overlay(m, 640, 400);
            got += o.pictures.empty() ? "-" : o.pictures[0].file + " ";
        }
        check(got == "a.png b.png c.png c.png ", "escolheu: " + got);
        v["seen"].number = 0.5;
        const Overlay::Picture p = build_overlay(m, 640, 400).pictures[0];
        check(p.x == 64 && p.y == 200 && p.l == 40 && p.color[2] == 0, "lugar ou cor errados");
    });
}
