// Editor without a window: commands, undo/redo, and placed.lua read back by the level loader.
#include "editor.h"
#include "edits.h"
#include "terrain_draw.h"
#include "support.h"
#include <cmath>

namespace {

const char* ARCHETYPES = R"(
ground {}
archetype { name = "rock", visual = "rock.glb" }
archetype { name = "hero", visual = "hero.fbx", hold = { visual = "rifle.fbx", support = "LeftHand" } }
)";

}  // namespace

Video& shared_test_video();  // test_graphics.cpp

void tests_editor() {
    test("editor: colocar, mover, girar, apagar, desfazer e refazer", [] {
        Edits e;
        check(e.run("place rock 1 0 2").ok && e.find("placed_1"), "place");
        check(e.run("place rock 5 0 5 90 1").ok && e.find("placed_2")->yaw == 90 && e.find("placed_2")->box[1] == 1, "place com giro");
        check(e.run("move placed_1 3 0 4").ok && e.find("placed_1")->x == 3, "move");
        check(e.run("turn placed_1 45").ok && e.find("placed_1")->yaw == 45, "turn");
        check(e.run("delete placed_2").ok && !e.find("placed_2"), "delete");
        check(e.run("undo").objects && e.find("placed_2"), "desfazer o apagar");
        check(e.run("undo").ok && e.find("placed_1")->yaw == 0, "desfazer o giro");
        check(e.run("redo").ok && e.find("placed_1")->yaw == 45, "refazer o giro");
        check(e.run("place rock 0 0 0").ok && e.find("placed_3") && !e.can_redo(), "comando novo apaga o refazer");
        e.run("delete placed_3");
        check(e.run("place rock 0 0 0").ok && e.find("placed_3"), "nome volta a ser o proximo livre");
    });
    test("editor: erros explicam e nao mudam nada", [] {
        Edits e;
        check(contains(e.run("move nada 1 2 3").message, "nao foi colocado"), "nome errado");
        check(contains(e.run("place rock 1").message, "Exemplo"), "faltam numeros");
        check(contains(e.run("adjust hero hold.nada 1").message, "pode:"), "campo errado");
        check(contains(e.run("adjust hero hold.support_at 1 2").message, "3 numero"), "quantidade errada");
        check(contains(e.run("voar").message, "nao existe"), "comando errado");
        check(!e.can_undo() && e.placed().empty(), "nada mudou");
    });
    test("editor: ajuste vale na hora e substitui o anterior do mesmo campo", [] {
        Edits e;
        EditResult r = e.run("adjust hero hold.support_at 0 0.03 0.35");
        check(r.ok && !r.objects && r.archetype == "hero" && r.values.size() == 3, "ajuste ao vivo");
        e.run("adjust hero hold.support_at 0 0.04 0.4");
        check(e.adjustments().size() == 1 && e.adjustments()[0].values[2] == 0.4, "substituiu");
    });
    test("editor: placed.lua escrito e lido de volta pela fase (giro na fisica, ajuste no arquetipo)", [] {
        Edits e;
        e.run("place rock 4 0 -2 90 0.5 0.75 2");
        e.run("adjust hero hold.support_at 0 0.03 0.35");
        const std::string text = e.to_lua();
        check(contains(text, "place { name = \"placed_1\", archetype = \"rock\", x = 4, y = 0, z = -2, yaw = 90, box = { 0.5, 0.75, 2 } }") &&
                  contains(text, "adjust { \"hero\", \"hold.support_at\", 0, 0.03, 0.35 }"),
              text);
        Game j;
        j.scripts.run_text(ARCHETYPES, "level.lua", j.world);
        j.scripts.run_text(text, "placed.lua", j.world);
        Object* o = find_object(j.world, "placed_1");
        check(o && !o->movable && o->archetype == "rock", "objeto colocado");
        const Vector3 p = j.world.physics.position(o->body);
        float q[4];
        j.world.physics.rotation(o->body, q);
        check(std::fabs(p.y - 0.75) < 1e-4 && std::fabs(p.x - 4) < 1e-4 && std::fabs(std::fabs(q[1]) - 0.7071f) < 1e-3f,
              "posicao " + num(p.x) + " " + num(p.y) + ", giro " + num(q[1]));
        const HeldItem& h = j.world.archetypes.at("hero").hold;
        check(h.has_support_at && h.support_at[2] == 0.35, "ajuste aplicado");
        Edits again;
        again.load(j.world);
        check(again.to_lua() == text, "ler e escrever de novo da o mesmo arquivo");
    });
    test("editor: copiar, caixa de 3 lados, e desfazer um ajuste pede recomecar", [] {
        Edits e;
        e.run("place rock 0 0 0 0 1 2 3");
        EditResult r = e.run("copy placed_1");
        const Placement* c = e.find("placed_2");
        check(r.objects && r.placed == "placed_2" && c && c->x == 2.5 && c->box[2] == 3, "copia ao lado");
        check(e.run("resize placed_2 0.5").ok && e.find("placed_2")->box[0] == 0.5, "cubo");
        check(!e.run("resize placed_2 1 2").ok && e.find("placed_2")->box[0] == 0.5, "2 numeros: erro, nada muda");
        e.run("adjust hero hold.support_at 0 0.03 0.35");
        r = e.run("undo");
        check(r.restart && !r.objects, "desfazer ajuste recomeca");
        r = e.run("undo");
        check(!r.restart && r.objects, "desfazer objeto nao recomeca");
    });
    test("editor: mudanca vale no mundo rodando, sem recomecar (outros objetos ficam onde estao)", [] {
        Game j;
        j.scripts.run_text(ARCHETYPES, "level.lua", j.world);
        j.scripts.run_text("box { name = \"crate\", x = 9, y = 3, z = 0 }", "level.lua", j.world);
        Editor ed;
        ed.run("place rock 1 0 1", j.world);
        ed.run("copy placed_1", j.world);
        check(find_object(j.world, "placed_1") && find_object(j.world, "placed_2") && ed.selected == "placed_2", "dois no mundo");
        ed.run("move placed_1 5 0 5", j.world);
        const Vector3 p = j.world.physics.position(find_object(j.world, "placed_1")->body);
        check(std::fabs(p.x - 5) < 1e-4 && std::fabs(p.y - 0.5) < 1e-4, "movido " + num(p.x));
        ed.run("delete placed_2", j.world);
        check(!find_object(j.world, "placed_2") && find_object(j.world, "crate"), "apagado; o resto fica");
        ed.run("undo", j.world);
        check(find_object(j.world, "placed_2") != nullptr, "desfeito no mundo");
    });
    test("editor: recomecar com o mesmo terreno mantem os pedacos na tela (sem piscar)", [] {
        Game j;
        j.scripts.run_text("terrain { seed = 3, size = 256, chunk = 64, height = 20, load_radius = 64 }", "t.lua", j.world);
        j.world.loading = false;
        update_terrain(j.world, true);
        TerrainMeshes t;
        t.sync(shared_test_video(), j.world, true);
        const size_t loaded = t.loaded();
        t.reset(shared_test_video(), j.world.terrain);
        check(loaded > 0 && t.loaded() == loaded, "mesmo terreno: " + std::to_string(t.loaded()) + " de " + std::to_string(loaded));
        TerrainConfig other = j.world.terrain;
        other.seed = 4;
        t.reset(shared_test_video(), other);
        check(t.loaded() == 0, "terreno diferente: refeito");
    });
    test("editor: W voa para onde a camera mira (subindo se olha para cima), sem entrar no chao", [] {
        Game j;
        j.scripts.run_text(ARCHETYPES, "level.lua", j.world);
        Editor e;
        View v;
        v.tilt = -0.5f, v.yaw = 0, v.distance = 5;  // eye below the point: looking up, toward -z
        float before[3], after[3];
        v.eye(before);
        Controls c;
        c.player[0].forward = true;
        for (int k = 0; k < 10; k++) e.input(j.world, v, c, 0.1f, 640, 400);
        v.eye(after);
        check(after[1] > before[1] + 1 && after[2] < before[2] - 1, "subiu " + num(after[1] - before[1]) + ", z " + num(after[2] - before[2]));
        v.tilt = 1.2f;  // looking down: stops just above the ground (y = 0 without terrain)
        for (int k = 0; k < 200; k++) e.input(j.world, v, c, 0.1f, 640, 400);
        v.eye(after);
        check(after[1] >= 0.29f && after[1] < 0.5f, "altura " + num(after[1]));
    });
    test("editor: place{} com arquetipo que nao existe explica", [] {
        Game j;
        j.scripts.run_text(ARCHETYPES, "level.lua", j.world);
        check(contains(error_of([&] { j.scripts.run_text("place { archetype = \"casa\" }", "placed.lua", j.world); }), "nao existe"),
              "erro");
    });
}
