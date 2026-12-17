// Walls and fences of the editor (fence{}): blocks over the ground, gaps, paths, saving, the mouse.
#include "editor.h"
#include "fence.h"
#include "gates.h"
#include "support.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>

namespace {

const char* HILLY = "terrain { seed = 5, size = 512, chunk = 64, height = 14, hills = 40, trees = 0, rocks = 0, load_radius = 100 }";
const char* FLAT = "terrain { seed = 5, size = 512, chunk = 64, height = 0, trees = 0, rocks = 0, load_radius = 100 }";

void open(Game& j, Editor& e, const std::string& level) {
    j.scripts.run_text(level, "l.lua", j.world);
    set_fences(j.world, j.world.fences);
    j.world.loading = false;
    update_terrain(j.world, true);
    e.toggle(j.world);
}
int blocks(const World& w) {
    return int(std::count_if(w.state.objects.begin(), w.state.objects.end(), [](const Object& o) { return o.archetype.rfind("fence_", 0) == 0; }));
}
// Is something in the way at that height over the ground, going across x, z along +-z?
bool blocked(const World& w, double x, double z, double up) {
    const double y = terrain_height(w.terrain, x, z) + up;
    return w.physics.raycast({x, y, z - 0.5}, {x, y, z + 0.5}) >= 0;
}

}  // namespace

void tests_fences() {
    test("muro: segue o chao sem fresta embaixo, tem a altura pedida, refaz so o que mudou quando o chao muda", [] {
        Game j;
        Editor e;
        open(j, e, HILLY);
        check(e.run("sculpt raise 0 10 16 4", j.world).ok && e.run("sculpt raise -22 12 7 1", j.world).ok, "morro");
        check(e.run("fence_new wall 2.5 -30 10", j.world).ok && blocks(j.world) == 0 && e.run("fence_add fence_001 30 10", j.world).ok, "dois pontos");
        double steepest = 0;
        for (double x = -29.9; x < 30; x += 0.37) {
            check(blocked(j.world, x, 10, 0.02) && blocked(j.world, x, 10, 1.9) && !blocked(j.world, x, 10, 3.3), "furo ou altura errada em x " + num(x));
            steepest = std::max(steepest, std::fabs(terrain_height(j.world.terrain, x + 0.5, 10) - terrain_height(j.world.terrain, x - 0.5, 10)));
        }
        check(steepest > 0.1, "o chao do teste e plano: " + num(steepest));
        const uint32_t far = find_object(j.world, "fence_001_2")->body;
        check(e.run("sculpt raise 25 10 4 3", j.world).ok && blocked(j.world, 25, 10, 2), "nao subiu com o chao");
        check(find_object(j.world, "fence_001_2")->body == far, "o outro lado foi refeito");
        check(e.run("fence_delete fence_001", j.world).ok && blocks(j.world) == 0 && e.run("undo", j.world).ok && blocked(j.world, 0, 10, 1), "apagar e desfazer");
    });
    test("muro: vao do portao abre, fica no lugar ao mexer nos pontos; fechar a volta; gravar e ler", [] {
        Game j;
        Editor e;
        open(j, e, FLAT);
        for (const char* c : {"fence_new wall 2.5 -20 0", "fence_add fence_001 20 0", "fence_gate fence_001 0 0.25 4"}) check(e.run(c, j.world).ok, c);
        auto gate = [&] { return !blocked(j.world, -10, 0, 1) && !blocked(j.world, -11.9, 0, 1) && blocked(j.world, -12.2, 0, 1) && blocked(j.world, -7.8, 0, 1); };
        check(gate(), "vao");
        check(e.run("fence_insert fence_001 1 0 0", j.world).ok && gate() && e.run("fence_insert fence_001 0 -20 20", j.world).ok && gate(), "vao mudou de lugar");
        const size_t n = e.edits.fences()[0].points.size();
        check(n == 4 && e.run("fence_close fence_001 on", j.world).ok && fence_stretches(e.edits.fences()[0]) == 4 && gate(), "fechar");
        check(blocked(j.world, 0, 10, 1), "o lado que fecha a volta");
        Game k;
        Editor o;
        open(k, o, std::string(FLAT) + " " + e.edits.to_lua());
        check(k.world.fences == e.edits.fences() && k.world.fence_pieces == j.world.fence_pieces && blocks(k.world) == blocks(j.world), "gravar e ler: " + e.edits.to_lua());
        check(e.run("fence_gate_erase fence_001 0", j.world).ok && blocked(j.world, -10, 0, 1), "tirar o vao");
        check(!e.run("fence_gate fence_001 9 0.5 3", j.world).ok && !e.run("fence_set fence_001 vidro 2", j.world).ok && !e.run("fence_new wall 99 0 0", j.world).ok, "erros");
    });
    test("cercas: tipos com frestas para ver, e o caminho dos soldados da a volta ou passa pelo portao", [] {
        Game j;
        Editor e;
        open(j, e, std::string(FLAT) + " navigation { size = 30, height = 1.8, radius = 0.3, step_height = 0.4, cell = 0.15 }");
        auto farthest = [&] {  // how far to the side the path goes, from one side of the fence to the other
            build_navigation(j.world);
            const double y = terrain_height(j.world.terrain, 0, 0);
            double side = 0;
            const auto path = j.world.navigation.path({0, y, -5}, {0, y, 5});
            for (const Vector3& p : path) side = std::max(side, std::fabs(p.x));
            return path.empty() || path.back().z < 4 ? -1 : side;
        };
        for (const char* kind : {"wall", "wood", "wire"}) {
            const std::string name = "fence_001";
            check(e.run("fence_new " + std::string(kind) + " 2 -20 0", j.world).ok && e.run("fence_add " + name + " 20 0", j.world).ok, kind);
            int open_at = 0;
            for (double up = 0.2; up < 1.9; up += 0.05) open_at += !blocked(j.world, 3.1, 0, up);
            check(std::string(kind) == "wall" ? open_at == 0 : open_at > 15, std::string(kind) + ": frestas " + std::to_string(open_at));
            check(farthest() > 19, std::string(kind) + ": atravessou, lado " + num(farthest()));
            check(e.run("fence_gate " + name + " 0 0.6 3", j.world).ok && farthest() > 2 && farthest() < 7, std::string(kind) + ": portao, lado " + num(farthest()));
            e.run("fence_delete " + name, j.world);
        }
    });
    test("muro com o mouse: cliques poem pontos, o botao do vao abre onde se clica, clique direito tira", [] {
        Game j;
        Editor e;
        open(j, e, FLAT);
        e.use_tool(Editor::Tool::fence), e.grid = false;
        View view;
        const float ground = float(terrain_height(j.world.terrain, 0, 0));
        view.target[0] = 0, view.target[1] = ground, view.target[2] = 0, view.distance = 30, view.tilt = 1.0f, view.yaw = 0;
        Controls none;
        e.input(j.world, view, none, 0.016f, 1280, 720);
        view.target[0] = 0, view.target[1] = ground, view.target[2] = 0, view.distance = 30, view.tilt = 1.0f, view.yaw = 0;
        auto click = [&](float x, float z, float up, bool right = false) {
            Controls c;
            const float p[3] = {x, ground + up, z};
            view.to_screen(p, 1280, 720, c.mouse_x, c.mouse_y);
            if (right) {
                c.mouse_right = true, e.input(j.world, view, c, 0.016f, 1280, 720), c.mouse_right = false;
                for (const std::string& k : e.input(j.world, view, c, 0.016f, 1280, 720)) check(e.run(k, j.world).ok, k);
                return;
            }
            c.mouse_left = c.mouse_left_down = true;
            for (const std::string& k : e.input(j.world, view, c, 0.016f, 1280, 720)) check(e.run(k, j.world).ok, k + ": " + e.message);
            c.mouse_left = c.mouse_left_down = false, e.input(j.world, view, c, 0.016f, 1280, 720);
        };
        click(-8, 0, 0), click(8, 0, 0);
        check(e.edits.fences().size() == 1 && e.edits.fences()[0].points.size() == 2 && std::fabs(e.edits.fences()[0].points[1].x - 8) < 0.1, "pontos: " + e.edits.to_lua());
        e.fence_gate = true, click(2, 0, 2);  // on the wall's face, high up
        const auto& f = e.edits.fences()[0];
        check(f.gaps.size() == 1 && f.points.size() == 2 && std::fabs(f.gaps[0].along - 0.625) < 0.03 && e.fence_gate, "vao (o botao continua ligado): " + e.edits.to_lua());
        click(-6, 0, 2);
        check(e.edits.fences()[0].gaps.size() == 2 && e.run("undo", j.world).ok, "segundo vao seguido");
        e.fence = e.edits.fences()[0].name, e.fence_gate = false;
        click(-4, 0, 2);
        check(f.points.size() == 3 && std::fabs(f.points[1].x + 4) < 0.3, "ponto no meio: " + e.edits.to_lua());
        click(float(f.points[1].x), 0, 0.3f, true);
        check(e.edits.fences()[0].points.size() == 2 && e.edits.fences()[0].gaps.size() == 1, "clique direito: " + e.edits.to_lua());
    });
    test("portao: fecha o vao e o caminho; aberto, os dois passam; grava, le e volta no tempo com ele no lugar", [] {
        Game j;
        Editor e;
        const std::string level = std::string(FLAT) + "\nnavigation { size = 30, radius = 0.3, height = 1.8, cell = 0.15 }\nbehavior(\"gate\", function(self) end)";
        open(j, e, level);
        for (const char* c : {"fence_new wall 2.85 -29.9 0", "fence_add fence_001 29.9 0", "fence_gate fence_001 0 0.5 4 1", "fence_gate fence_001 0 0.8 3"}) check(e.run(c, j.world).ok, c);
        e.toggle(j.world);  // closing the editor makes the paths again
        auto across = [&](double x) {
            const auto way = j.world.navigation.path({x, 0.5, -6}, {x, 0.5, 6});
            double far = 0;
            for (const Vector3& p : way) far = std::max(far, std::fabs(p.x - x));
            return !way.empty() && way.back().z > 5.5 && far < 3;
        };
        Object* leaf = find_object(j.world, "fence_001_gate0");
        check(leaf && leaf->behavior == "gate" && blocked(j.world, 0, 0, 1) && blocked(j.world, -1.9, 0, 0.1) && blocked(j.world, 1.9, 0, 2.5), "folha fechada");
        check(!across(0) && across(17.9), "fechado: o caminho so passa no vao sem portao");
        const auto opener = j.world.navigation.path({0, 0.5, -6}, {0, 0.5, 6}, true);
        check(opener.size() == 2 && opener.back().z > 5.5, "quem abre portoes vai reto por ele");
        const Snapshot shut = snapshot(j.world);
        j.scripts.run_text("behavior(\"gate\", function(self) game.slide(self, 1) end)", "g.lua", j.world);
        j.world.loading = false;
        step(j.scripts, j.world), step(j.scripts, j.world);
        check(!blocked(j.world, 0, 0, 1) && !blocked(j.world, -1.9, 0, 1) && !blocked(j.world, 1.9, 0, 1) && across(0), "aberto: vao livre e caminho reto");
        check(gate_open(j.world.gates[0], *find_object(j.world, "fence_001_gate0")) > 0.999, "aberto inteiro");
        restore(j.world, shut), sync_gates(j.world);
        check(blocked(j.world, 0, 0, 1) && !across(0), "voltar no tempo fecha");
        const std::string lua = e.edits.to_lua();
        check(lua.find("gates = \"0\"") != std::string::npos, lua);
        Game k;
        k.scripts.run_text(level + "\n" + lua, "l.lua", k.world), set_fences(k.world, k.world.fences);
        check(k.world.gates.size() == 1 && blocked(k.world, 0, 0, 1), "ler de volta");
        e.toggle(j.world);
        check(e.run("fence_gate_leaf fence_001 0 off", j.world).ok && !blocked(j.world, 0, 0, 1) && j.world.gates.empty(), "tirar o portao deixa o vao");
    });
    test("portao largo: vaos encostados viram um so, com uma folha so; longe, continuam dois", [] {
        Game j;
        Editor e;
        open(j, e, FLAT);
        for (const char* c : {"fence_new wall 2.85 -30 0", "fence_add fence_001 30 0", "fence_gate fence_001 0 0.5 4 1", "fence_gate fence_001 0 0.75 4 1", "fence_gate fence_001 0 0.575 4"}) check(e.run(c, j.world).ok, c);
        const auto& gaps = e.edits.fences()[0].gaps;
        check(gaps.size() == 2 && j.world.gates.size() == 2 && std::fabs(gaps[0].width - 8.5) < 1e-6 && std::fabs(gaps[0].along * 60 - 32.25) < 1e-6 && gaps[0].gate, "juntou: " + e.edits.to_lua());
        check(std::fabs(j.world.gates[0].travel - 8.65) < 1e-6 && blocked(j.world, 2.25, 0, 1), "uma folha so, que anda o vao todo");
        check(e.run("fence_gate_width fence_001 1 16", j.world).ok && gaps.size() == 1 && e.fence_gap == 0, "alargar ate o outro: " + e.edits.to_lua());
        check(e.run("undo", j.world).ok && gaps.size() == 2, "desfazer");
    });
    test("rede de energia (cables{}): predio novo liga a rede mais perta pelo ponto de conexao; segue o predio; nivel trocado; sem fios, sem energia", [] {
        Game j;
        Editor e;
        open(j, e, std::string(FLAT) + "\narchetype { name = \"block_a\" }\narchetype { name = \"block_power_point\" }\ncables { to = { \"Gerador\" } }\n"
                   "building { name = \"Gerador1\", of = \"Gerador\", level = 1, pieces = { { \"block_a\", 0, 0, 0, 4, 0.1, 4 } } }\n"
                   "building { name = \"Gerador2\", of = \"Gerador\", level = 2, pieces = { { \"block_a\", 0, 0, 0, 5, 0.1, 5 }, { \"block_a\", 0, 0, 0, 1, 2, 1 } } }\n"
                   "building { name = \"Casa\", pieces = { { \"block_a\", 0, 0, 0, 5, 0.1, 4 }, { \"block_power_point\", -5, 1, 0, 0.1, 0.2, 0.2 } } }");
        check(e.run("place building/Gerador1 0 0 0", j.world).ok && e.run("place building/Casa 70 0 0", j.world).ok, e.message);
        const Fence* c = e.edits.cable_of("Casa");
        check(c && e.edits.powered_by("Casa") == std::vector<std::string>{"Gerador1"}, "sem rede: " + e.edits.to_lua());
        check(c->points.size() == 4 && std::fabs(c->points.front().x - 63.5) < 0.01 && std::fabs(c->points.back().x - 5.5) < 0.01, "pelo ponto de conexao: " + e.edits.to_lua());
        check(std::count_if(j.world.fence_pieces.begin(), j.world.fence_pieces.end(), [](const Placement& q) { return q.archetype == "fence_cable" && q.x > 63.55 && q.x < 65 && std::fabs(q.z) < 0.01 && q.yaw == 0; }) >= 5, "fio do poste ate a caixa");
        const double mid = c->points[1].x, next = c->points[2].x;
        check(blocked(j.world, mid, 0, 3) && blocked(j.world, (mid + next) / 2, 0, 6.7) && !blocked(j.world, (mid + next) / 2, 0, 3), "poste e fio");
        check(e.run("place building/Casa 70 0 40", j.world).ok && e.edits.powered_by("Casa 2") == std::vector<std::string>{"Gerador1"}, "segunda: " + e.edits.to_lua());
        check(e.edits.fences().back().points.back().x == 63.5 && e.edits.fences().back().points.back().z == 0, "sai do poste mais perto da rede: " + e.edits.to_lua());
        check(e.run("shift @Casa 10 0 0", j.world).ok && std::fabs(e.edits.fences()[0].points.front().x - 73.5) < 0.01 && e.edits.fences()[0].points[1].x == mid, "movido: " + e.edits.to_lua());
        check(!e.edits.powered_by("Casa").empty() && !e.edits.powered_by("Casa 2").empty(), "a ponta foi junto");
        check(e.run("renew @Gerador1 Gerador2", j.world).ok && e.edits.powered_by("Casa") == std::vector<std::string>{"Gerador2"}, "nivel: " + e.edits.to_lua());
        check(e.run("cable @Casa -", j.world).ok && e.edits.powered_by("Casa").empty() && !blocked(j.world, mid, 0, 3), "sem fios");
        check(e.run("undo", j.world).ok && e.run("delete_set @Gerador2", j.world).ok && e.edits.powered_by("Casa").empty() && e.edits.cable_of("Casa"), "gerador apagado: fios ficam, sem energia");
    });
    test("rede desenhada na ferramenta Muros: poste perto liga; fio novo sai de qualquer poste; solto nao liga", [] {
        Game j;
        Editor e;
        open(j, e, std::string(FLAT) + "\narchetype { name = \"block_a\" }\ncables { to = { \"Gerador\" } }\n"
                   "building { name = \"Gerador\", pieces = { { \"block_a\", 0, 0, 0, 4, 0.1, 4 } } }\n"
                   "building { name = \"Casa\", pieces = { { \"block_a\", 0, 0, 0, 5, 0.1, 4 } } }");
        for (const char* c : {"place building/Gerador 0 0 0", "place building/Casa 60 0 0", "place building/Casa 40 0 60", "cable @Casa -", "cable @Casa_2 -"}) check(e.run(c, j.world).ok, c);
        check(e.edits.fences().empty() && e.edits.powered_by("Casa").empty(), "limpo: " + e.edits.to_lua());
        check(e.run("fence_new cable 7 57 6", j.world).ok && e.run("fence_add fence_001 30 10", j.world).ok && e.edits.powered_by("Casa").empty(), "so o predio");
        check(e.run("fence_add fence_001 6 3", j.world).ok && e.edits.powered_by("Casa") == std::vector<std::string>{"Gerador"}, "ligado: " + e.edits.to_lua());
        check(e.run("cable_branch fence_001 1 35 40", j.world).ok && e.run("fence_add fence_002 38 54", j.world).ok && e.edits.powered_by("Casa 2") == std::vector<std::string>{"Gerador"}, "ramo: " + e.edits.to_lua());
        check(e.edits.fences()[1].points.front().x == 30, "o ramo sai do poste");
        check(e.run("fence_new cable 7 100 100", j.world).ok && e.run("fence_add fence_003 110 100", j.world).ok && e.edits.network("Gerador").size() == 2, "solto nao entra");
        check(e.run("fence_move fence_001 1 30 30", j.world).ok && !e.edits.powered_by("Casa 2").empty(), "o ramo vai junto com o poste");
    });
    test("predio pronto (building{}): entra inteiro, girado, com nome proprio; desfazer tira tudo", [] {
        Game j;
        Editor e;
        open(j, e, std::string(FLAT) + "\narchetype { name = \"block_a\" }\nbuilding { name = \"Guarita\", pieces = { { \"block_a\", 0, 0, 0, 2, 0.1, 1, 45 }, { \"block_a\", 1, 0.2, 0, 0.1, 1, 0.5 } } }");
        check(std::count(e.catalog.begin(), e.catalog.end(), "building/Guarita") == 1, "na lista");
        check(e.run("place building/Guarita 10 0 5 90", j.world).ok && e.run("place building/Guarita 20 0 5", j.world).ok, e.message);
        const auto& p = e.edits.placed();
        check(p.size() == 4 && p[0].yaw == 135 && p[1].yaw == 90 && p[1].group == "Guarita" && p[3].group == "Guarita 2" && std::fabs(p[1].x - 10) < 1e-6 && std::fabs(p[1].z - 4) < 1e-6, e.edits.to_lua());
        check(j.world.physics.raycast({10.4, 1, 3.5}, {10.4, 1, 4.5}) >= 0 && j.world.physics.raycast({10.4, 1, 4.2}, {10.4, 1, 4.8}) < 0, "corpo girado");
        check(e.run("undo", j.world).ok && e.edits.placed().size() == 2, "desfazer");
    });
    test("predio: renew troca pela versao nova no mesmo lugar e giro; pintura das pecas iguais fica; renomeado tambem", [] {
        const std::string kinds = std::string(FLAT) + "\narchetype { name = \"block_a\" }\nbuilding { name = \"Posto\", pieces = { { \"block_a\", 0, 0, 0, 3, 0.1, 2 }, { \"block_a\", 1, 0.2, 2, 2, 1, 0.1 }, { \"block_a\", -2, 0.2, -1, 0.1, 1, 0.5, 90 }";
        Game j, newer;
        Editor e, after;
        open(j, e, kinds + " } }");
        for (const char* c : {"place building/Posto 10 1 5 90", "place building/Posto 30 0 5", "group @Posto_2 Entrada", "spin @Entrada 30", "paint placed_2 4 ff0000 block", "place block_a 60 0 0"}) check(e.run(c, j.world).ok, c);
        check(e.run("renew @Posto", j.world).ok && contains(e.message, "mais nova"), "igual: " + e.message);
        open(newer, after, kinds + ", { \"block_a\", 0, 2.2, 0, 3, 0.1, 2 } } }");
        newer.world.placed = j.world.placed;
        check(contains(e.edits.to_lua(), "spot = \"0 0 0 0 Posto\""), "o mapa guarda de onde veio: " + e.edits.to_lua());
        for (Placement& p : newer.world.placed)
            if (p.name == "placed_3") p.box[0] = 0.7;  // he changed this one
        after.edits.load(newer.world);
        const double angle = after.edits.find("placed_4")->yaw;
        check(after.run("renew @Posto", newer.world).ok, after.message);
        const auto them = after.edits.pieces_of("Posto");
        const Placement* roof = after.edits.find(them.back());
        check(them.size() == 4 && after.edits.find("placed_2")->paint[4] == 0xff0000 && !after.edits.find("placed_3"), after.edits.to_lua());
        check(std::fabs(roof->x - 10) < 0.01 && std::fabs(roof->y - 3.2) < 0.01 && std::fabs(roof->z - 5) < 0.01 && std::fabs(roof->yaw - 90) < 0.01, "teto: " + after.edits.to_lua());
        check(after.run("renew @Entrada", newer.world).ok && after.edits.pieces_of("Entrada").size() == 4, "renomeado: " + after.message);
        check(std::fabs(after.edits.find(after.edits.pieces_of("Entrada").back())->yaw - angle) < 0.01 && after.edits.find("placed_7"), "giro, e a peca solta fica");
        check(after.run("undo", newer.world).ok && after.edits.pieces_of("Entrada").size() == 3, "desfazer");
        for (const bool kept : {true, false}) {  // all its pieces changed; an older map does not keep the spot
            for (Placement& p : newer.world.placed) {
                p.box[1] += 0.01;
                if (!kept) p.spot.clear();
            }
            after.edits.load(newer.world);
            check(after.run("renew @Posto", newer.world).ok && contains(after.message, "Confira") == !kept, after.message);
            const Placement* floor = after.edits.find(after.edits.pieces_of("Posto")[0]);
            check(std::fabs(floor->x - 10) < 0.4 && std::fabs(floor->y - 1) < 0.01 && std::fabs(floor->z - 5) < 0.4 && std::fabs(floor->yaw - 90) < 0.01, after.edits.to_lua());
        }
    });
    test("predio: niveis (building{ of, level }): renew @Predio Outro troca de nivel no mesmo lugar e giro; nome segue o nivel", [] {
        Game j;
        Editor e;
        open(j, e, std::string(FLAT) + "\narchetype { name = \"block_a\" }\nbuilding { name = \"G1\", of = \"G\", level = 1, pieces = { { \"block_a\", 0, 0, 0, 2, 0.1, 2 }, { \"block_a\", 1, 0.2, 0, 0.5, 0.5, 0.5 } } }"
                     "\nbuilding { name = \"G2\", of = \"G\", level = 2, pieces = { { \"block_a\", 0, 0, 0, 3, 0.1, 2 }, { \"block_a\", 2, 0.2, 0, 0.5, 1, 0.5 }, { \"block_a\", -2, 0.2, 0, 0.5, 1, 0.5 } } }");
        check(e.edits.levels_of("G1").size() == 2 && e.edits.levels_of("G2")[1].second == "G2" && e.edits.levels_of("X").empty(), "niveis");
        check(e.run("place building/G1 10 1 5 90", j.world).ok && e.run("renew @G1 G2", j.world).ok, e.message);
        const auto them = e.edits.pieces_of("G2");
        check(them.size() == 3 && e.edits.pieces_of("G1").empty() && e.edits.ready_made("G2") == "G2", e.edits.to_lua());
        const Placement* side = e.edits.find(them.back());
        check(std::fabs(side->x - 10) < 0.01 && std::fabs(std::fabs(side->z - 5) - 2) < 0.01 && std::fabs(side->y - 1.2) < 0.01, "girado no lugar: " + e.edits.to_lua());
        check(e.run("renew @G2 G1", j.world).ok && e.edits.pieces_of("G1").size() == 2 && e.run("undo", j.world).ok && e.edits.pieces_of("G2").size() == 3, "volta e desfaz");
    });
    test("muro com modelos (fence_look{}): cobrem o muro inteiro, o lado de fora para fora; a folha do portao anda junto", [] {
        Game j;
        Editor e;
        const std::string looks = "\nkit { name = \"b\" }\nfence_look { kind = \"wall\", piece = \"b/W\", post = \"b/P\" }\nfence_look { kind = \"gate\", piece = \"b/L\", post = \"b/GP\", rail = \"b/R\", height = 2.6, length = 4.3 }";
        open(j, e, std::string(FLAT) + looks);
        for (const char* c : {"fence_new wall 2.85 0 0", "fence_add fence_001 20 0", "fence_add fence_001 20 14", "fence_add fence_001 0 14", "fence_close fence_001 on", "fence_gate fence_001 0 0.5 4 1"}) check(e.run(c, j.world).ok, c);
        double long_ = 0;
        int walls = 0, posts = 0, gate_posts = 0, leaves = 0, rails = 0;
        for (const FenceSkin& k : j.world.fence_skins) {
            const double a = k.yaw * 3.14159265 / 180, ox = std::sin(a), oz = std::cos(a);  // its +z: the outside
            if (k.archetype == "b/W") {
                walls++, long_ += 2 * k.along;
                const double mx = k.x + std::cos(a) * k.along, mz = k.z - std::sin(a) * k.along;
                check(k.along > 0.85 && k.along < 1.15 && k.up == 1, "esticou demais: " + num(k.along));
                check((mx + ox - 10) * (mx + ox - 10) + (mz + oz - 7) * (mz + oz - 7) > (mx - 10) * (mx - 10) + (mz - 7) * (mz - 7), "virado para dentro em " + num(mx) + " " + num(mz));
            }
            posts += k.archetype == "b/P", gate_posts += k.archetype == "b/GP", leaves += k.archetype == "b/L" && k.leaf, rails += k.archetype == "b/R";
        }
        check(std::fabs(long_ - 64) < 0.01 && posts == 4 && gate_posts == 2 && leaves == 1 && rails == 1, num(long_) + " m, " + num(posts) + " pilares, " + num(gate_posts) + " do portao, " + num(leaves) + " " + num(rails));
        check(e.run("fence_delete fence_001", j.world).ok && j.world.fence_skins.empty(), "apagar");
    });
    test("trocar blocos por modelos (trade{}): toca so nos que tem modelo; desfaz num passo", [] {
        Game j;
        Editor e;
        open(j, e, std::string(FLAT) + "\nkit { name = \"n\" }\narchetype { name = \"t\" }\narchetype { name = \"leaf\" }\narchetype { name = \"z\" }\ntrade { from = \"t\", to = { \"n/A\", \"n/B\" }, lift = 0.4, drop = { \"leaf\" } }");
        for (const char* c : {"place t 0 1 0 30", "place leaf 0 3 0", "place t 5 1 0", "place z 9 0 0"}) check(e.run(c, j.world).ok, c);
        check(e.edits.tradable() == 2 && e.run("trade_blocks", j.world).ok, e.message);
        const auto& p = e.edits.placed();
        check(p.size() == 3 && p[0].archetype == "n/A" && p[1].archetype == "n/B" && std::fabs(p[0].y - 1.4) < 1e-9 && p[0].yaw == 30 && p[2].archetype == "z", e.edits.to_lua());
        check(!e.run("trade_blocks", j.world).ok && e.run("undo", j.world).ok && e.edits.placed().size() == 4, "desfazer");
    });
}
