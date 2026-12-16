// Editor without a window: commands, undo/redo, and placed.lua read back by the level loader.
#include "collision_mesh.h"
#include "editing.h"
#include "editor.h"
#include "edits.h"
#include "terrain_draw.h"
#include "support.h"
#include <cmath>
#include <filesystem>
#include <fstream>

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
    test("editor: o chao aparece em volta da camera, longe do jogador (so desenhado, a fisica nao muda)", [] {
        Game j;
        j.scripts.run_text("terrain { seed = 3, size = 1024, chunk = 64, height = 20, load_radius = 64 }", "t.lua", j.world);
        j.world.loading = false;
        update_terrain(j.world, true);
        TerrainMeshes t;
        t.sync(shared_test_video(), j.world, true);
        const size_t game = t.loaded(), bodies = j.world.state.chunks.size();
        std::vector<DrawItem> before;
        t.add_to_scene(j.world, SceneMeshes{}, before);
        t.around = true, t.around_x = 400, t.around_z = -300;  // the editor's camera, far away
        t.sync(shared_test_video(), j.world, true);
        std::vector<DrawItem> after;
        t.add_to_scene(j.world, SceneMeshes{}, after);
        check(t.loaded() > game && j.world.state.chunks.size() == bodies && after.size() > before.size(),
              "pedacos " + std::to_string(game) + " -> " + std::to_string(t.loaded()) + ", desenhos " +
              std::to_string(before.size()) + " -> " + std::to_string(after.size()));
        t.around = false;
        t.sync(shared_test_video(), j.world, true);
        check(t.loaded() == game, "editor desligado: so os do jogo");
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
    test("editor: grade de 2 m, giro de 90, andar de 3 m, copia continua a parede", [] {
        Game j;
        j.scripts.run_text(ARCHETYPES, "level.lua", j.world);
        Editor e;
        float p[3] = {2.9f, 0.37f, -1.1f};
        e.snap(p);
        check(p[0] == 2 && std::fabs(p[1] - 0.25f) < 1e-5f && p[2] == -2, "ponto " + num(p[0]) + " " + num(p[1]) + " " + num(p[2]));
        e.run("place rock 2 0 0 15 1 1.5 0.1", j.world);  // a wall 2 m wide, a little turned
        View v;
        Controls c;
        c.rotate_left = true;
        auto out = e.input(j.world, v, c, 0.1f, 640, 400);
        check(!out.empty() && out.back() == "turn placed_1 90.00", out.empty() ? "nada" : out.back());
        e.run(out.back(), j.world);
        c = {};
        c.raise = true;
        out = e.input(j.world, v, c, 0.1f, 640, 400);
        check(!out.empty() && out.back() == "move placed_1 2.00 3.00 0.00", out.empty() ? "nada" : out.back());
        c = {};
        c.duplicate = true;
        out = e.input(j.world, v, c, 0.1f, 640, 400);
        e.run(out.back(), j.world);
        const Placement* copy = e.edits.find("placed_2");
        check(copy && std::fabs(copy->x - 2) < 0.01 && std::fabs(copy->z + 2) < 0.01, out.back());  // turned 90: along -z
        e.grid = false;
        float q[3] = {2.9f, 0.37f, -1.1f};
        e.snap(q);
        check(q[0] == 2.9f && q[2] == -1.1f, "sem grade fica onde esta");
    });
    test("editor: M traz a peca, ou o predio inteiro, para onde o mouse aponta; nada escolhido, nada acontece", [] {
        Game j;
        j.scripts.run_text(ARCHETYPES, "level.lua", j.world);
        Editor e;
        e.run("place rock 2 0 0 0 1", j.world), e.run("place rock 6 0 0 0 1", j.world);
        View v;
        v.distance = 40, v.tilt = 1.2f;
        Controls c;
        c.bring = true, c.mouse_x = 320, c.mouse_y = 60;
        e.choose("");
        check(e.input(j.world, v, c, 0.1f, 640, 400).empty(), "nada escolhido");
        float from[3], dir[3];
        v.ray(320, 60, 640, 400, from, dir);
        const float far = -from[1] / dir[1], x = from[0] + dir[0] * far, z = from[2] + dir[2] * far;
        e.choose("placed_1");
        auto out = e.input(j.world, v, c, 0.1f, 640, 400);
        check(out.size() == 1 && out[0].rfind("move placed_1 ", 0) == 0, out.empty() ? "nada" : out[0]);
        e.run(out[0], j.world);
        const Placement* p = e.edits.find("placed_1");
        check(std::fabs(p->x - x) <= 1 && std::fabs(p->z - z) <= 1, "peca em " + num(p->x) + " " + num(p->z) + ", mouse em " + num(x) + " " + num(z));
        e.run("undo", j.world), e.choose_set({"placed_1", "placed_2"});
        out = e.input(j.world, v, c, 0.1f, 640, 400);
        check(out.size() == 1, "predio");
        e.run(out[0], j.world);
        const Placement *a = e.edits.find("placed_1"), *b = e.edits.find("placed_2");
        check(std::fabs((a->x + b->x) / 2 - x) <= 0.5 && std::fabs((a->z + b->z) / 2 - z) <= 0.5 && std::fabs(b->x - a->x - 4) < 1e-6, "o meio dele vai para o mouse");
    });
    test("editor: place{} com arquetipo que nao existe explica", [] {
        Game j;
        j.scripts.run_text(ARCHETYPES, "level.lua", j.world);
        check(contains(error_of([&] { j.scripts.run_text("place { archetype = \"casa\" }", "placed.lua", j.world); }), "nao existe"),
              "erro");
    });
    test("colisao: arquivo de triangulos le de volta e junta pontos repetidos", [] {
        const CollisionMesh c = weld({0, 0, 0, 2, 0, 0, 2, 3, 0, 2, 3, 0, 0, 3, 0, 0, 0, 0}, {0, 1, 2, 3, 4, 5, 0, 0, 1});
        check(c.points.size() == 12 && c.triangles.size() == 6, "4 pontos, 2 triangulos (o achatado sai)");
        CollisionMesh back;
        check(read_collision(write_collision(c, "teste"), back).empty() && back.points == c.points && back.triangles == c.triangles,
              "ida e volta");
        check(!read_collision("x\npoints 1\n0 0 0\ntriangles 1\n0 0 5\n", back).empty(), "ponto que nao existe");
    });
    test("kit: peca do kit vira arquetipo e colide com os triangulos do modelo (nao com a caixa)", [] {
        const std::string folder = (std::filesystem::temp_directory_path() / "claie_kit_test").string();
        std::filesystem::create_directories(folder + "/collision/kit");
        // A wall 2 m wide and 3 m tall, from the pivot (x 0 to 2) at z = 0: the box around the pivot covers x -1 to 1.
        const CollisionMesh wall = weld({0, 0, 0, 2, 0, 0, 2, 3, 0, 0, 3, 0}, {0, 1, 2, 0, 2, 3});
        std::ofstream(folder + "/collision/kit/wall.col", std::ios::binary) << write_collision(wall, "teste");
        Game j;
        j.world.folder = folder;
        j.scripts.run_text("kit { name = \"kit\" }\nplace { archetype = \"kit/wall\", x = 0, y = 0, z = 0, box = { 1, 1.5, 0.1 } }",
                           "level.lua", j.world);
        check(j.world.archetypes.at("kit/wall").visual == "kit/wall.fbx", "arquetipo da peca");
        check(j.world.state.objects.size() == 1 && j.world.state.objects[0].shape == ShapeKind::mesh, "forma de triangulos");
        PhysicsWorld& p = j.world.physics;
        check(std::fabs(p.raycast({1.5, 1, -1}, {1.5, 1, 1}) - 0.5) < 0.01, "bate na parede onde o modelo esta");
        check(p.raycast({-0.5, 1, -1}, {-0.5, 1, 1}) < 0, "passa onde so a caixa estaria");
        check(!ensure_archetype(j.world, "kit/a/b") && !ensure_archetype(j.world, "outro/wall"), "nomes que nao sao pecas");
        Archetype door;  // the picture of a piece not placed yet: its archetype, without touching the world
        const size_t before = j.world.archetypes.size();
        check(kit_archetype(j.world, "kit/door", door) && door.visual == "kit/door.fbx" && j.world.archetypes.size() == before,
              "peca ainda nao colocada");
        std::filesystem::remove_all(folder);
    });
    test("colisao: parede com porta vira poucas caixas e o vao fica livre", [] {
        // Wall 2 m wide, 3 m tall, 10 cm thick, door from x 0.8 to 1.6 and up to 2.2 m: three closed blocks.
        std::vector<float> points;
        std::vector<uint32_t> tris;
        auto block = [&](float x0, float y0, float z0, float x1, float y1, float z1) {
            const uint32_t f = uint32_t(points.size() / 3);
            for (int c = 0; c < 8; c++) points.insert(points.end(), {c & 1 ? x1 : x0, c & 2 ? y1 : y0, c & 4 ? z1 : z0});
            const uint32_t faces[6][4] = {{0, 1, 3, 2}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 3, 7, 6}, {0, 2, 6, 4}, {1, 3, 7, 5}};
            for (const auto& q : faces) tris.insert(tris.end(), {f + q[0], f + q[1], f + q[2], f + q[0], f + q[2], f + q[3]});
        };
        block(0, 0, 0, 0.8f, 3, 0.1f), block(1.6f, 0, 0, 2, 3, 0.1f), block(0.8f, 2.2f, 0, 1.6f, 3, 0.1f);
        block(0.3f, 1, 0.1f, 0.35f, 1.05f, 0.15f);  // a handle: too small to count
        block(0, 0.38f, 0.1f, 0.8f, 0.43f, 0.15f), block(1.6f, 0.38f, 0.1f, 2, 0.43f, 0.15f);  // trims on both sides
        block(0.75f, 0, 0.1f, 0.8f, 2.2f, 0.15f);                                              // and on the frame
        block(0.7f, 0, 0.1f, 1.7f, 0.07f, 0.3f);                                               // a sill
        const CollisionMesh c = fit_boxes(weld(points, tris));
        check(!c.boxes.empty() && c.boxes.size() / 6 <= 3, std::to_string(c.boxes.size() / 6) + " caixas");
        CollisionMesh back;
        check(read_collision(write_collision(c, "teste"), back).empty() && back.boxes.size() == c.boxes.size(), "ida e volta");
        const std::string folder = (std::filesystem::temp_directory_path() / "claie_box_test").string();
        std::filesystem::create_directories(folder + "/collision/kit");
        std::ofstream(folder + "/collision/kit/door.col", std::ios::binary) << write_collision(c, "teste");
        Game j;
        j.world.folder = folder;
        j.scripts.run_text("kit { name = \"kit\" }\nplace { archetype = \"kit/door\", x = 0, y = 0, z = 0, box = { 1, 1.5, 0.05 } }",
                           "level.lua", j.world);
        PhysicsWorld& p = j.world.physics;
        check(p.raycast({0.4, 1, -1}, {0.4, 1, 1}) > 0, "bate na parede");
        check(p.raycast({1.9, 2, -1}, {1.9, 2, 1}) > 0, "bate do outro lado");
        check(p.raycast({1.2, 2.6, -1}, {1.2, 2.6, 1}) > 0, "bate em cima do vao");
        check(p.raycast({1.2, 1, -1}, {1.2, 1, 1}) < 0, "passa pelo vao da porta");
        check(p.raycast({1.2, 0.4, -1}, {1.2, 0.4, 1}) < 0, "os frisos nao fecham o vao");
        check(p.raycast({1.2, 0.03, -1}, {1.2, 0.03, 1}) < 0, "a soleira baixa nao segura o personagem");
        check(std::fabs(p.raycast({0.4, 1, -1}, {0.4, 1, 1}) - 0.5) < 0.02, "a caixa fica onde a parede esta");
        std::filesystem::remove_all(folder);
    });
}
