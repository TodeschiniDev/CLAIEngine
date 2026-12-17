// Pieces that meet (snap_tool.cpp): B sits what is chosen on what is under it; a dragged piece sticks to its neighbor.
#include "editor.h"
#include "support.h"
#include <cmath>

namespace {

const char* LEVEL = R"(
ground {}
archetype { name = "rock", visual = "rock.glb" }
archetype { name = "k/lamp" }
)";

const Placement& at(Editor& e, const char* name) { return *e.edits.find(name); }

}  // namespace

void tests_snap() {
    test("editor: B assenta a peca no chao ou em cima de outra; um predio desce inteiro", [] {
        Game j;
        j.scripts.run_text(LEVEL, "level.lua", j.world);
        Editor e;
        e.run("place rock 0 2.5 0 0 1 0.5 1", j.world);    // floating
        e.run("place rock 5 0 0 0 1 0.5 1", j.world);      // a table, 1 m high
        e.run("place rock 5 3 0 0 0.3 0.3 0.3", j.world);  // floating over the table
        View v;
        Controls c;
        c.settle = true;
        for (const char* n : {"placed_1", "placed_3"}) {
            e.choose(n);
            auto out = e.input(j.world, v, c, 0.1f, 640, 400);
            check(out.size() == 1, n + std::string(": ") + (out.empty() ? "nada" : out[0]));
            e.run(out[0], j.world);
        }
        check(std::fabs(at(e, "placed_1").y) < 0.02, "no chao: " + num(at(e, "placed_1").y));
        check(std::fabs(at(e, "placed_3").y - 1) < 0.02, "na mesa: " + num(at(e, "placed_3").y));
        e.run("delete placed_3", j.world), e.run("move placed_1 0 2 0", j.world), e.run("move placed_2 5 2.5 0", j.world);
        e.choose_set({"placed_1", "placed_2"});
        auto out = e.input(j.world, v, c, 0.1f, 640, 400);
        check(out.size() == 1 && out[0].rfind("shift ", 0) == 0, out.empty() ? "nada" : out[0]);
        e.run(out[0], j.world);
        check(std::fabs(at(e, "placed_1").y) < 0.02 && std::fabs(at(e, "placed_2").y - 0.5) < 0.02,
              "juntos: " + num(at(e, "placed_1").y) + " " + num(at(e, "placed_2").y));
    });
    test("editor: peca arrastada gruda na vizinha (encostada ou alinhada); com Alt, nao", [] {
        Game j;
        j.scripts.run_text(LEVEL, "level.lua", j.world);
        Editor e;
        e.run("place rock 0 0 0 0 1 1 0.2", j.world);  // a wall 2 m long along x
        const double half[3] = {1, 1, 0.2};
        float p[3] = {2.17f, 0, 0.12f};
        e.stick(j.world, "rock", 0, half, "", p);
        check(std::fabs(p[0] - 2) < 0.001 && std::fabs(p[2]) < 0.001, "ponta com ponta: " + num(p[0]) + " " + num(p[2]));
        float q[3] = {0.1f, 0, 1.4f};  // turned 90: its 0.2 side meets the wall's face
        e.stick(j.world, "rock", 90, half, "", q);
        check(std::fabs(q[2] - 1.2) < 0.001, "de lado, encostada: " + num(q[0]) + " " + num(q[2]));
        float r[3] = {6, 0, 0};
        e.stick(j.world, "rock", 0, half, "", r);
        check(r[0] == 6.0f, "longe fica onde esta");
        float s[3] = {2.1f, 0, 0};
        e.stick(j.world, "rock", 30, half, "", s);
        check(s[0] == 2.1f, "girada de outro jeito nao gruda");
    });
    test("editor: modelo de kit solto nunca flutua: posto, movido ou copiado, pousa no chao ou no que esta embaixo; blocos nao", [] {
        Game j;
        j.scripts.run_text(LEVEL, "level.lua", j.world);
        Editor e;
        e.run("place k/lamp 0 2.5 0 0 0.2 1 0.2", j.world);  // in the air
        check(std::fabs(at(e, "placed_1").y) < 0.02, "posto no ar: " + num(at(e, "placed_1").y));
        e.run("place rock 5 0 0 0 1 0.5 1", j.world);  // a table, 1 m high
        e.run("move placed_1 5 3 0", j.world);
        check(std::fabs(at(e, "placed_1").y - 1) < 0.02, "na mesa: " + num(at(e, "placed_1").y));
        e.run("copy placed_1 -5 0", j.world);
        check(std::fabs(at(e, "placed_3").y) < 0.02, "copia ao lado da mesa: " + num(at(e, "placed_3").y));
        e.run("place rock 0 3 8 0 1 0.5 1", j.world);
        check(std::fabs(at(e, "placed_4").y - 3) < 0.02, "bloco fica onde foi posto: " + num(at(e, "placed_4").y));
        check(e.run("undo", j.world).ok && e.run("undo", j.world).ok && std::fabs(at(e, "placed_1").y - 1) < 0.02, "desfaz num passo");
    });
}
