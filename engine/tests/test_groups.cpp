// Buildings in the editor (pieces moved, turned, copied, deleted as one; the soldiers' points inside go along) and
// the saved versions of a map.
#include "editor.h"
#include "scene.h"
#include "support.h"
#include "terrain.h"
#include "versions.h"
#include <algorithm>
#include <cmath>
#include <tuple>
#include <filesystem>
#include <fstream>

namespace {

const char* LEVEL = R"(
terrain { seed = 1, hills = 12, trees = 0, rocks = 0 }
archetype { name = "block", visual = "none.glb" }
archetype { name = "man", visual = "none.glb", animations = { idle = "i.fbx" } }
)";
// A hut turned 0: floor, two walls, a crate inside; one loose rock outside.
const char* HUT[] = {"place block 10 5 20 0 3 0.25 2", "place block 10 5.5 18.1 0 3 1.5 0.1", "place block 12.9 5.5 20 0 0.1 1.5 2",
                     "place block 9 5.5 20.5 30 0.4 0.4 0.4", "place block 30 5 20 0 0.5 0.5 0.5"};

bool at(const Edits& e, const char* name, double x, double y, double z, double yaw = 0) {
    const Placement* p = e.find(name);
    return p && std::fabs(p->x - x) < 1e-6 && std::fabs(p->y - y) < 1e-6 && std::fabs(p->z - z) < 1e-6 && std::fabs(p->yaw - yaw) < 1e-6;
}

Edits hut() {
    Edits e;
    for (const char* c : HUT) check(e.run(c).ok, c);
    check(e.run("patrol_new 9 19").ok && e.run("patrol_add patrol_001 40 20").ok, "patrulha");
    const EditResult r = e.run("group placed_1,placed_2,placed_3,placed_4 Posto do Sul");
    check(r.ok && r.set.size() == 4 && e.groups() == std::vector<std::string>{"Posto do Sul"}, r.message);
    return e;
}

}  // namespace

void tests_groups() {
    test("predio: anda inteiro com a patrulha de dentro; um desfazer traz tudo de volta", [] {
        Edits e = hut();
        const std::string before = e.to_lua();
        check(contains(before, "group = \"Posto do Sul\""), before);
        check(e.run("shift @Posto_do_Sul 5 1 -2").ok && at(e, "placed_1", 15, 6, 18) && at(e, "placed_4", 14, 6.5, 18.5, 30) && at(e, "placed_5", 30, 5, 20), "andou");
        const auto& pts = e.patrol("patrol_001")->points;
        check(pts[0].x == 14 && pts[0].z == 17 && pts[1].x == 40, "so o ponto de dentro vai junto");
        check(e.run("undo").patrols && e.to_lua() == before && e.patrol("patrol_001")->points[0].x == 9, "desfeito");
    });
    test("predio: gira em volta do meio, 4 vezes 90 = como era; copia com nome novo; apaga inteiro", [] {
        Edits e = hut();
        e.run("spin @Posto_do_Sul 90 10 20");
        check(at(e, "placed_3", 10, 5.5, 17.1, 90), num(e.find("placed_3")->x) + " " + num(e.find("placed_3")->z));
        const Edits::Bounds b = e.bounds(e.pieces_of("Posto do Sul"));
        check(std::fabs(b.x1 - b.x0 - 4) < 1e-6 && std::fabs(b.z1 - b.z0 - 6) < 1e-6, "medidas trocadas");
        for (int i = 0; i < 3; i++) e.run("spin @Posto_do_Sul 90 10 20");
        check(at(e, "placed_3", 12.9, 5.5, 20) && at(e, "placed_4", 9, 5.5, 20.5, 30), "uma volta inteira");
        EditResult r = e.run("copy_set @Posto_do_Sul 10 0 0");
        check(r.set.size() == 4 && e.pieces_of("Posto do Sul 2").size() == 4 && at(e, "placed_6", 20, 5, 20), r.message);
        check(e.run("copy_set @Posto_do_Sul_2 10 0 0").ok && e.pieces_of("Posto do Sul 3").size() == 4, "terceiro");
        check(e.run("delete_set @Posto_do_Sul").ok && e.placed().size() == 9 && !e.find("placed_1"), "apagado");
    });
    test("varios predios de uma vez: as patrulhas de cada um vao junto; a copia nao se mistura; * e tudo", [] {
        Edits e = hut();
        e.run("group placed_5 Pedra"), e.run("place block 60 5 20 0 3 0.25 2"), e.run("patrol_new 61 20");
        const std::string before = e.to_lua();
        auto x = [&](const char* route) { return e.patrol(route)->points[0].x; };
        check(e.run("shift @Posto_do_Sul 1 0 0").ok && x("patrol_001") == 10 && x("patrol_002") == 61, "um");
        check(e.run("shift placed_1,placed_2,placed_3,placed_4,placed_5 1 0 0").ok && x("patrol_001") == 11 && x("patrol_002") == 61, "dois predios");
        check(e.run("shift placed_1,placed_5 1 0 0").ok && x("patrol_001") == 11, "so uma parte do predio: a patrulha fica");
        e.run("undo");
        check(e.run("shift * 1 0 0").set.size() == 6 && x("patrol_001") == 12 && x("patrol_002") == 62 && e.patrol("patrol_001")->points[1].x == 41, "tudo");
        e.run("undo"), e.run("undo"), e.run("undo");
        check(e.to_lua() == before, "desfeito");
        check(e.run("copy_set * 0 0 50").ok && e.pieces_of("Posto do Sul").size() == 4 && e.pieces_of("Posto do Sul 2").size() == 4 && e.pieces_of("Pedra 2").size() == 1, "copias");
        check(e.run("delete_set *").ok && e.placed().empty() && !e.run("shift * 1 0 0").ok, "apagar tudo");
    });
    test("predio: o que e posto dentro entra nele, fora nao; tirar, juntar, e erros explicam", [] {
        Edits e = hut();
        e.run("place block 11 5.5 20"), e.run("place block 18 5.5 20"), e.run("place block 11 25 20");
        check(e.find("placed_6")->group == "Posto do Sul" && e.find("placed_7")->group.empty() && e.find("placed_8")->group.empty(), "dentro, ao lado, muito acima");
        e.run("move placed_7 9 5.5 19");
        check(e.find("placed_7")->group == "Posto do Sul", "arrastado para dentro");
        check(e.run("ungroup placed_7").ok && e.pieces_of("Posto do Sul").size() == 5, "tirado");
        check(contains(e.run("shift @Nada 1 0 0").message, "@Nada") && contains(e.run("spin placed_1,nada 90").message, "nada"), "erros");
        check(e.run("group placed_7,placed_8 Posto do Sul").ok && e.pieces_of("Posto do Sul").size() == 7, "juntar a um que existe");
        e.run("ungroup placed_8"), e.run("group placed_8,placed_5 Torre");
        check(!e.run("group @Torre Posto do Sul").ok, "nome de outro predio");
    });
    test("predio: o mouse escolhe inteiro, clique duplo so a peca, arrastar leva tudo pelo chao", [] {
        Game j;
        j.scripts.run_text("ground {} archetype { name = \"block\", visual = \"none.glb\" }", "level.lua", j.world);
        Editor ed;
        for (const char* c : HUT) ed.run(c, j.world);
        ed.run("group placed_1,placed_2,placed_3,placed_4 Posto", j.world), ed.run("shift @Posto 0 -5 0", j.world);
        ed.choose(""), ed.on = true;
        View v;
        v.target[0] = 10, v.target[1] = 0.5f, v.target[2] = 20, v.tilt = 1.3f, v.distance = 25;
        auto frame = [&](float x, float y, bool held, bool down, float dt = 0.02f, bool shift = false) {
            Controls c;
            c.mouse_x = x, c.mouse_y = y, c.mouse_left = held, c.mouse_left_down = down, c.mouse_left_up = !held, c.fast = shift;
            std::vector<std::string> out = ed.input(j.world, v, c, dt, 640, 400);
            for (const std::string& line : out) check(ed.run(line, j.world).ok, line);
            return out;
        };
        const float spot[3] = {8, 0.5f, 19};  // the floor, away from the gizmo (in the middle)
        float x, y;
        check(v.to_screen(spot, 640, 400, x, y), "na tela");
        frame(x, y, true, true), frame(x, y, false, false);
        check(ed.many() && ed.chosen.size() == 4 && !ed.edits.can_redo(), "escolheu " + std::to_string(ed.chosen.size()) + ", " + ed.selected);
        frame(0, 0, false, false, 1);
        frame(x, y, true, true);
        const std::vector<std::string> none = frame(x + 40, y + 30, true, false);
        std::vector<DrawItem> scene(1);
        for (size_t i = 0; i < j.world.state.objects.size(); i++)
            if (j.world.state.objects[i].name == "placed_1") scene[0].object = int(i);
        scene[0].model.m[12] = 10;
        ed.markers(j.world, 0, scene);
        const float seen = scene[0].model.m[12];
        const std::vector<std::string> out = frame(x + 40, y + 30, false, false);
        const Placement moved = *ed.edits.find("placed_1");
        check(none.empty() && out.size() == 1 && contains(out[0], "shift @Posto ") && moved.x != 10, "arrastou: " + (out.empty() ? "nada" : out[0]));
        check(std::fabs(seen - moved.x) < 0.01, "durante o arrasto aparece onde vai cair: " + num(seen) + ", caiu em " + num(moved.x) + ": " + out[0]);
        check(moved.x > 11.5 && moved.x < 14.5 && moved.y == 0, "acompanha o mouse: " + out[0]);
        ed.run("undo", j.world);
        frame(0, 0, false, false, 1);
        frame(x, y, true, true), frame(x, y, false, false), frame(x, y, true, true), frame(x, y, false, false);
        check(!ed.many() && !ed.selected.empty() && ed.inside == "Posto", "clique duplo: so a peca");
        ed.choose("");
        frame(0, 0, false, false, 1), frame(1, 1, true, true), frame(639, 399, true, false), frame(639, 399, false, false);
        check(ed.chosen.size() >= 4 && ed.edits.find("placed_1")->x == 10, "do chao vazio, sem Shift: " + std::to_string(ed.chosen.size()));
        frame(0, 0, false, false, 1), frame(1, 1, true, true), frame(1, 1, false, false);
        check(!ed.many() && ed.selected.empty(), "clique no vazio solta tudo");
        Controls all;
        all.select_all = true;
        ed.input(j.world, v, all, 0.02f, 640, 400);
        check(ed.chosen.size() == 5 && ed.edits.set_text(ed.chosen) == "*", "Ctrl+A");
        ed.choose("");
        frame(0, 0, false, false, 1), frame(1, 1, true, true, 0.02f, true), frame(639, 399, true, false, 0.02f, true), frame(639, 399, false, false, 0.02f, true);
        check(ed.chosen.size() >= 4, "retangulo: " + std::to_string(ed.chosen.size()));
    });
    test("predio: aplainar deixa o chao rente ao piso e o resto como estava", [] {
        Game j;
        j.scripts.run_text(LEVEL, "level.lua", j.world);
        Editor ed;
        for (const char* c : HUT) ed.run(c, j.world);
        ed.run("group placed_1,placed_2,placed_3,placed_4 Posto", j.world);
        const double far_before = terrain_height(j.world.terrain, 30, 40);
        check(ed.run("level_set @Posto", j.world).ok, "aplainar");
        for (double x : {7.0, 10.0, 13.0})
            for (double z : {18.0, 20.0, 22.0}) check(std::fabs(terrain_height(j.world.terrain, x, z) - 5.44) < 0.02, num(terrain_height(j.world.terrain, x, z)));
        check(terrain_height(j.world.terrain, 30, 40) == far_before, "longe nao muda");
        ed.run("undo", j.world);
        check(std::fabs(terrain_height(j.world.terrain, 10, 20) - 5.44) > 0.05, "desfeito");
    });
    test("predio ao lado de uma estrada: aplainado, o barranco nao mexe nele, nem quando ela muda; suavizar solta", [] {
        Game j;
        j.scripts.run_text(LEVEL, "level.lua", j.world);
        Editor ed;
        for (const char* c : HUT) ed.run(c, j.world);
        ed.run("group placed_1,placed_2,placed_3,placed_4 Posto", j.world);
        for (const char* c : {"road_new dirt 5 22 -20", "road_add road_001 22 60", "road_bank road_001 3", "sculpt raise 22 20 25 9", "level_set @Posto"})
            check(ed.run(c, j.world).ok, c);
        auto flat = [&](const char* when) {
            for (double x : {7.0, 10.0, 13.0})
                for (double z : {18.0, 20.0, 22.0}) check(std::fabs(terrain_height(j.world.terrain, x, z) - 5.44) < 0.03, std::string(when) + ": " + num(terrain_height(j.world.terrain, x, z)));
        };
        flat("aplainado");
        check(ed.run("road_bank road_001 1", j.world).ok && ed.run("road_add road_001 40 80", j.world).ok, "muda a estrada");
        flat("com a estrada mudada");
        const std::string text = write_tile(*j.world.terrain.layer->tiles.begin()->second, j.world.terrain.samples - 1);
        TerrainTile back;
        check(read_tile(text, j.world.terrain.samples - 1, back).empty() && back.firm == j.world.terrain.layer->tiles.begin()->second->firm, "arquivo guarda o chao firme");
        const double firm = firm_height(*j.world.terrain.layer, j.world.terrain.chunk / (j.world.terrain.samples - 1), 10, 20);
        for (int k = 0; k < 10; k++) ed.run("sculpt smooth 10 20 6 0.5", j.world);
        const double loose = firm_height(*j.world.terrain.layer, j.world.terrain.chunk / (j.world.terrain.samples - 1), 10, 20);
        check(firm > 0.99 && loose < 0.1, "suavizar solta: " + num(firm) + " -> " + num(loose));
    });
    test("versoes do mapa: salvar, mexer, voltar, desfazer a volta; ela abre sozinha como mapa", [] {
        namespace fs = std::filesystem;
        const std::string folder = (fs::temp_directory_path() / "claie_versions_test").string(), here = folder + "/maps/a";
        fs::remove_all(folder), fs::create_directories(here);
        std::ofstream(folder + "/level.lua") << LEVEL;
        std::ofstream(folder + "/behaviors.lua") << "";
        std::ofstream(here + "/map.lua") << "return {}\n";
        std::string error;
        auto j = new_match(folder, error, "a");
        check(j != nullptr, error);
        Editor ed;
        auto run = [&](const std::string& line) {  // as the window: every change goes to the files
            const EditResult r = ed.run(line, j->world);
            check(r.ok, line + ": " + r.message);
            std::ofstream(here + "/placed.lua", std::ios::binary) << ed.edits.to_lua();
            ed.edits.save_terrain(here), ed.edits.save_roads(here), ed.edits.save_patrols(here);
            return r;
        };
        for (const char* c : HUT) run(c);
        run("group placed_1,placed_2,placed_3,placed_4 Posto"), run("sculpt raise 0 0 5 2"), run("patrol_new 3 3");
        const std::string first = ed.edits.to_lua();
        const double hill = terrain_height(j->world.terrain, 0, 0);
        run("version_save Primeira ideia");
        const std::vector<MapVersion> all = map_versions(here);
        check(all.size() == 1 && all[0].name == "Primeira ideia" && all[0].when.size() == 16, "lista");
        run("delete_set @Posto"), run("sculpt lower 0 0 5 1"), run("patrol_delete patrol_001");
        const std::string second = ed.edits.to_lua();
        run("version_load " + all[0].id);
        check(ed.edits.to_lua() == first && find_object(j->world, "placed_1") && std::fabs(terrain_height(j->world.terrain, 0, 0) - hill) < 1e-9 && j->world.patrols.size() == 1, "voltou");
        check(fs::exists(here + "/patrols/patrol_001.patrol"), "arquivos tambem");
        run("undo");
        check(ed.edits.to_lua() == second && !find_object(j->world, "placed_1") && j->world.patrols.empty(), "desfez a volta");
        check(map_versions(here).size() == 2, "a de antes ficou guardada");
        auto old = new_match(folder, error, "a/versions/" + all[0].id);
        check(old && old->world.placed.size() == 5, "abre como mapa: " + error);
        check(!ed.run("version_load ../a", j->world).ok && !ed.run("version_delete ..", j->world).ok, "nada fora da pasta");
        run("version_delete " + all[0].id);
        check(map_versions(here).size() == 1 && fs::exists(here + "/placed.lua"), "apagada so ela");
        fs::remove_all(folder);
    });
    test("pintura: um lado da parede inteira, um bloco, o interior; grava, desfaz e nao mexe na fisica", [] {
        Game j;
        j.scripts.run_text("archetype { name = 'b', color = {1, 1, 1} }", "l.lua", j.world);
        j.world.loading = false;
        Editor e;
        e.toggle(j.world);
        // floor, roof; the south wall in two blocks with a door between, its top part; north, east and west; a crate
        for (const char* c : {"place b 0 0 0 0 3 0.25 3", "place b 0 3.5 0 0 3.2 0.1 3.2", "place b -1.85 0.5 -2.85 0 1.15 1.5 0.15", "place b 1.85 0.5 -2.85 0 1.15 1.5 0.15",
                              "place b 0 2.8 -2.85 0 0.7 0.35 0.15", "place b 0 0.5 2.85 0 3 1.5 0.15", "place b -2.85 0.5 0 0 0.15 1.5 2.7", "place b 2.85 0.5 0 90 2.7 1.5 0.15",
                              "place b 1 0.5 1 0 0.4 0.4 0.4"})
            check(e.run(c, j.world).ok, c);
        check(e.run("group * Casa", j.world).ok, "casa");
        auto colors = [&] {
            int n = 0;
            for (const Placement& p : e.edits.placed()) n += int(std::count_if(p.paint.begin(), p.paint.end(), [](int c) { return c >= 0; }));
            return n;
        };
        const uint32_t body = find_object(j.world, "placed_3")->body;
        const std::string clean = e.edits.to_lua();
        const EditResult side = e.run("paint placed_3 5 c04030", j.world);
        check(side.ok && colors() == 3 && e.edits.find("placed_5")->paint[5] == 0xc04030, side.message + ", lado de fora: " + std::to_string(colors()));
        check(e.run("undo", j.world).ok && e.run("paint placed_3 5 c04030 block", j.world).ok && colors() == 1, "um bloco");
        e.run("undo", j.world);
        check(e.run("paint_inside @Casa 203040", j.world).ok, "interior");
        for (const auto& [piece, inside, outside] : {std::tuple{"placed_3", 4, 5}, {"placed_5", 4, 5}, {"placed_6", 5, 4}, {"placed_7", 0, 1}, {"placed_8", 5, 4}}) {
            const auto& paint = e.edits.find(piece)->paint;
            check(paint[size_t(inside)] == 0x203040 && paint[size_t(outside)] == -1, std::string(piece) + ": dentro " + std::to_string(paint[size_t(inside)]) + " fora " + std::to_string(paint[size_t(outside)]));
        }
        check(e.edits.find("placed_9")->paint[0] == -1 && e.edits.find("placed_1")->paint[2] == -1, "caixote e piso ficam");
        check(find_object(j.world, "placed_3")->body == body && find_object(j.world, "placed_3"), "a parede foi refeita");
        std::vector<DrawItem> scene = build_scene(j.world, {1, 2, 3});
        const size_t before = scene.size();
        add_paint(j.world, {1, 2, 3}, scene);
        check(int(scene.size() - before) == colors(), "folhas de tinta: " + std::to_string(scene.size() - before));
        Game k;
        k.scripts.run_text("archetype { name = 'b', color = {1, 1, 1} } " + e.edits.to_lua(), "l.lua", k.world);
        check(k.world.placed == e.edits.placed(), "gravar e ler");
        check(e.run("paint_inside @Casa none", j.world).ok && e.edits.to_lua() == clean, "borracha");
        check(!e.run("paint placed_3 9 c04030", j.world).ok && !e.run("paint placed_3 1 azul", j.world).ok, "erros");
    });
}
