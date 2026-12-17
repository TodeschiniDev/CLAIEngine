// The power network in the editor (cables{}, fences of kind "cable"): links, connection points, the rules.
#include "editor.h"
#include "fence.h"
#include "gates.h"
#include "support.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>

namespace {

const char* FLAT = "terrain { seed = 5, size = 512, chunk = 64, height = 0, trees = 0, rocks = 0, load_radius = 100 }";

void open(Game& j, Editor& e, const std::string& level) {
    j.scripts.run_text(level, "l.lua", j.world);
    set_fences(j.world, j.world.fences);
    j.world.loading = false;
    update_terrain(j.world, true);
    e.toggle(j.world);
}
// Is something in the way at that height over the ground, going across x, z along +-z?
bool blocked(const World& w, double x, double z, double up) {
    const double y = terrain_height(w.terrain, x, z) + up;
    return w.physics.raycast({x, y, z - 0.5}, {x, y, z + 0.5}) >= 0;
}

}  // namespace

void tests_power() {
    test("rede de energia (cables{}): predio novo liga a rede mais perta pelo ponto de conexao; segue o predio; nivel trocado; sem fios, sem energia", [] {
        Game j;
        Editor e;
        open(j, e, std::string(FLAT) + "\narchetype { name = \"block_a\" }\narchetype { name = \"block_power_point\" }\ncables { to = { \"Gerador\" } }\n"
                   "building { name = \"Gerador1\", of = \"Gerador\", level = 1, pieces = { { \"block_a\", 0, 0, 0, 4, 0.1, 4 } } }\n"
                   "building { name = \"Gerador2\", of = \"Gerador\", level = 2, pieces = { { \"block_a\", 0, 0, 0, 5, 0.1, 5 }, { \"block_a\", 0, 0, 0, 1, 2, 1 } } }\n"
                   "building { name = \"Casa\", pieces = { { \"block_a\", 0, 0, 0, 5, 0.1, 4 }, { \"block_power_point\", -5, 1, 0, 0.1, 0.2, 0.2 }, { \"block_power_point\", 5, 1, 0, 0.1, 0.2, 0.2 }, "
                   "{ \"block_power_point\", 0, 1, 4, 0.2, 0.2, 0.1 }, { \"block_power_point\", 0, 1, -4, 0.2, 0.2, 0.1 } } }");
        check(e.run("place building/Gerador1 0 0 0", j.world).ok && e.run("place building/Casa 70 0 0", j.world).ok, e.message);
        const Fence* c = e.edits.cable_of("Casa");
        check(c && e.edits.powered_by("Casa") == std::vector<std::string>{"Gerador1"}, "sem rede: " + e.edits.to_lua());
        check(c->points.size() == 4 && std::fabs(c->points.front().x - 63.5) < 0.01 && std::fabs(c->points.back().x - 5.5) < 0.01, "pelo ponto de conexao: " + e.edits.to_lua());
        check(std::count_if(j.world.fence_pieces.begin(), j.world.fence_pieces.end(), [](const Placement& q) { return q.archetype == "fence_cable" && q.x > 63.55 && q.x < 65 && std::fabs(q.z) < 0.01 && q.yaw == 0; }) >= 5, "fio do poste ate a caixa");
        auto boxes = [&](double x0, double x1) {
            return std::count_if(j.world.fence_pieces.begin(), j.world.fence_pieces.end(), [&](const Placement& q) { return q.archetype == "fence_power_box" && q.x > x0 && q.x < x1; });
        };
        check(boxes(64, 66) == 1 && boxes(66, 80) == 0 && !blocked(j.world, 75, 0, 1.2), "a caixa so no lado ligado; os outros pontos nao aparecem");
        check(e.edits.pole_problem(77, 0) != "" && e.edits.pole_problem(66, -6) == "", "outro lado do mesmo predio: nao");
        const double mid = c->points[1].x, next = c->points[2].x;
        check(blocked(j.world, mid, 0, 3) && blocked(j.world, (mid + next) / 2, 0, 6.7) && !blocked(j.world, (mid + next) / 2, 0, 3), "poste e fio");
        check(e.run("place building/Casa 70 0 40", j.world).ok && e.edits.powered_by("Casa 2") == std::vector<std::string>{"Gerador1"}, "segunda: " + e.edits.to_lua());
        check(e.edits.fences().back().points.back().x == 63.5 && e.edits.fences().back().points.back().z == 0, "sai do poste mais perto da rede: " + e.edits.to_lua());
        check(e.run("shift @Casa 10 0 0", j.world).ok && std::fabs(e.edits.fences()[0].points.front().x - 73.5) < 0.01 && e.edits.fences()[0].points[1].x == mid, "movido: " + e.edits.to_lua());
        check(!e.edits.powered_by("Casa").empty() && !e.edits.powered_by("Casa 2").empty(), "a ponta foi junto");
        check(e.run("renew @Gerador1 Gerador2", j.world).ok && e.edits.powered_by("Casa") == std::vector<std::string>{"Gerador2"}, "nivel: " + e.edits.to_lua());
        check(e.run("cable @Casa -", j.world).ok && e.edits.fences().empty() && e.edits.powered_by("Casa").empty() && !blocked(j.world, mid, 0, 3), "sem fios");
        check(e.run("undo", j.world).ok && e.run("delete_set @Gerador2", j.world).ok && e.edits.powered_by("Casa").empty() && e.edits.cable_of("Casa"), "gerador apagado: fios ficam, sem energia");
    });
    test("rede desenhada na ferramenta Muros: sai sempre do gerador; fio novo de qualquer poste; nada solto; longe da estrada", [] {
        Game j;
        Editor e;
        open(j, e, std::string(FLAT) + "\narchetype { name = \"block_a\" }\ncables { to = { \"Gerador\" } }\n"
                   "building { name = \"Gerador\", pieces = { { \"block_a\", 0, 0, 0, 4, 0.1, 4 } } }\n"
                   "building { name = \"Casa\", pieces = { { \"block_a\", 0, 0, 0, 5, 0.1, 4 } } }");
        for (const char* c : {"place building/Gerador 0 0 0", "place building/Casa 60 0 0", "place building/Casa 40 0 60", "cable @Casa_2 -", "cable @Casa -"}) check(e.run(c, j.world).ok, c + (": " + e.message));
        check(e.edits.fences().empty() && e.edits.powered_by("Casa").empty(), "limpo: " + e.edits.to_lua());
        check(!e.run("fence_new cable 7 57 6", j.world).ok && e.edits.fences().empty(), "comecar longe do gerador: nao");
        check(e.run("fence_new cable 7 6 3", j.world).ok && e.run("fence_add fence_001 30 10", j.world).ok && e.edits.powered_by("Casa").empty(), "do gerador");
        check(e.run("fence_add fence_001 57 6", j.world).ok && e.edits.powered_by("Casa") == std::vector<std::string>{"Gerador"}, "ligado: " + e.edits.to_lua());
        check(e.run("cable_branch fence_001 1 35 40", j.world).ok && e.run("fence_add fence_002 38 54", j.world).ok && e.edits.powered_by("Casa 2") == std::vector<std::string>{"Gerador"}, "ramo: " + e.edits.to_lua());
        check(e.edits.fences()[1].points.front().x == 30, "o ramo sai do poste");
        check(!e.run("fence_new cable 7 100 100", j.world).ok, "solto: nao");
        check(!e.run("fence_delete fence_001", j.world).ok && !e.run("fence_erase fence_001 1", j.world).ok, "deixaria o ramo solto: nao");
        check(e.run("fence_move fence_001 1 30 30", j.world).ok && !e.edits.powered_by("Casa 2").empty(), "o ramo vai junto com o poste");
        check(e.run("road_new street 8 10 -40", j.world).ok && e.run("road_add road_001 50 -40", j.world).ok, "estrada: " + e.message);
        check(!e.run("fence_add fence_002 30 -33", j.world).ok && e.run("fence_add fence_002 30 -29", j.world).ok, "1,5 m da calcada: " + e.message);
        check(e.edits.pole_problem(30, -33) != "" && e.edits.pole_problem(30, -29) == "", "o x vermelho do editor");
    });
    test("rede de energia: atualizar o predio leva o poste ao ponto de conexao novo", [] {
        Game j;
        Editor e;
        open(j, e, std::string(FLAT) + "\narchetype { name = \"block_a\" }\narchetype { name = \"block_power_point\" }\ncables { to = { \"Gerador\" } }\n"
                   "building { name = \"Gerador\", pieces = { { \"block_a\", 0, 0, 0, 4, 0.1, 4 } } }\n"
                   "building { name = \"Casa1\", of = \"Casa\", level = 1, pieces = { { \"block_a\", 0, 0, 0, 5, 0.1, 4 } } }\n"
                   "building { name = \"Casa2\", of = \"Casa\", level = 2, pieces = { { \"block_a\", 0, 0, 0, 5, 0.1, 4 }, { \"block_power_point\", 0, 1, 4, 0.2, 0.2, 0.1 } } }");
        check(e.run("place building/Gerador 0 0 0", j.world).ok && e.run("place building/Casa1 60 0 0", j.world).ok && !e.edits.powered_by("Casa1").empty(), "pelos lados: " + e.edits.to_lua());
        check(e.run("renew @Casa1 Casa2", j.world).ok, e.message);
        std::string casa;
        for (const std::string& g : e.edits.groups())
            if (g != "Gerador") casa = g;
        check(!e.edits.powered_by(casa).empty() && std::fabs(e.edits.fences()[0].points.front().z - 5.5) < 0.01, "o poste foi para o ponto: " + e.edits.to_lua());
    });
    test("rede de energia: poste de luz (cables{ poles }) fica na linha como poste, pega a energia dela e leva o ponto junto", [] {
        Game j;
        Editor e;
        open(j, e, std::string(FLAT) + "\narchetype { name = \"block_a\" }\narchetype { name = \"block_lamp\" }\ncables { to = { \"Gerador\" }, poles = { \"block_lamp\" } }\n"
                   "building { name = \"Gerador\", pieces = { { \"block_a\", 0, 0, 0, 4, 0.1, 4 } } }");
        const double g0 = terrain_height(j.world.terrain, 30, 0);
        check(e.run("place building/Gerador 0 0 0", j.world).ok && e.run("place block_lamp 30 " + std::to_string(g0) + " 0 0 2.25", j.world).ok && e.run("place block_lamp 30 " + std::to_string(g0) + " 20 0 2.25", j.world).ok, e.message);
        check(e.run("road_new street 8 20 24", j.world).ok && e.run("road_add road_001 40 24", j.world).ok, "estrada: " + e.message);
        check(e.run("fence_new cable 7 6 3", j.world).ok && e.run("fence_add fence_001 30.4 0.3", j.world).ok, "ate o poste de luz: " + e.message);
        PowerGrid g = e.edits.power_nets();
        check(g.poles.size() == 1 && g.poles[0] == std::vector<std::string>{"placed_2"}, "na rede: " + e.edits.to_lua());
        auto count = [&](const char* kind) { return std::count_if(j.world.fence_pieces.begin(), j.world.fence_pieces.end(), [&](const Placement& q) { return q.archetype == kind; }); };
        check(count("fence_cable_pole") == 1, "nenhum poste novo em cima do poste de luz");
        double top = 0;
        for (const Placement& q : j.world.fence_pieces)
            if (q.archetype == "fence_cable" && q.x > 29) top = q.y;
        check(top - g0 > 4 && top - g0 < 4.5, "o fio chega no alto dele: " + std::to_string(top));
        check(e.edits.pole_problem(30, 20) == "" && e.edits.pole_problem(31.5, 20) != "", "perto da estrada: so em cima do poste de luz");
        check(e.run("fence_add fence_001 30 20", j.world).ok && e.edits.power_nets().poles[0].size() == 2, "outro poste de luz, junto da estrada: " + e.edits.to_lua());
        check(e.run("shift placed_2 0 0 3", j.world).ok && e.edits.fences()[0].points[1].z == 3 && e.edits.power_nets().poles[0].size() == 2, "movido: " + e.edits.to_lua());
    });
    test("rede de energia: o fio nunca passa a menos de 3 m do chao; num morro, a linha automatica poe um poste no alto", [] {
        Game j;
        Editor e;
        open(j, e, std::string(FLAT) + "\narchetype { name = \"block_a\" }\ncables { to = { \"Gerador\" } }\n"
                   "building { name = \"Gerador\", pieces = { { \"block_a\", 0, 0, 0, 4, 0.1, 4 } } }\n"
                   "building { name = \"Casa\", pieces = { { \"block_a\", 0, 0, 0, 5, 0.1, 4 } } }");
        check(e.run("place building/Gerador 0 0 0", j.world).ok, e.message);
        check(e.run("sculpt raise 30 0 12 4", j.world).ok && e.run("sculpt raise 30 0 8 4", j.world).ok, "morro: " + e.message);
        const double hill = terrain_height(j.world.terrain, 30, 0) - terrain_height(j.world.terrain, 6, 3);
        check(hill > 4, "morro baixo: " + std::to_string(hill));
        check(!e.run("fence_new cable 7 6 3", j.world).ok || !e.run("fence_add fence_001 55 0", j.world).ok, "por cima do morro: nao");
        check(e.run("place building/Casa 62 0 0", j.world).ok && !e.edits.powered_by("Casa").empty(), "ligada pelo morro: " + e.edits.to_lua());
        const Fence& f = e.edits.fences().back();
        bool on_top = false;
        for (const FencePoint& p : f.points) on_top = on_top || std::hypot(p.x - 30, p.z) < 8;
        check(on_top, "poste no alto: " + e.edits.to_lua());
    });
    test("rede de energia: poste so no ponto da caixa dentro do circulo dela; muro a 3 m ou mais dos predios, nos dois sentidos", [] {
        Game j;
        Editor e;
        open(j, e, std::string(FLAT) + "\narchetype { name = \"block_a\" }\narchetype { name = \"block_power_point\" }\ncables { to = { \"Gerador\" } }\n"
                   "walls { clear = 3, beside = { \"Posto\" } }\n"
                   "building { name = \"Gerador\", pieces = { { \"block_a\", 0, 0, 0, 4, 0.1, 4 } } }\n"
                   "building { name = \"Posto\", pieces = { { \"block_a\", 0, 0, 0, 1, 1, 1 } } }\n"
                   "building { name = \"Casa\", pieces = { { \"block_a\", 0, 0, 0, 5, 0.1, 4 }, { \"block_power_point\", 5, 1, 0, 0.1, 0.2, 0.2 } } }");
        check(e.run("place building/Gerador 0 0 0", j.world).ok && e.run("place building/Casa 40 0 0", j.world).ok, e.message);
        check(e.edits.pole_problem(46.5, 0) == "" && e.edits.pole_problem(46, 2) != "" && e.edits.pole_problem(49, 0) == "", "circulo da caixa: so no ponto");
        check(!e.run("fence_new wall 2.85 40 6", j.world).ok && e.run("fence_new wall 2.85 40 7.5", j.world).ok, "muro novo perto: nao; " + e.message);
        { auto a = e.run("fence_add fence_002 44 6", j.world); auto b = e.run("fence_add fence_002 50 7.5", j.world); check(!a.ok && b.ok, "trecho passando perto: nao; " + a.message + " | " + b.message); }
        check(!e.run("place building/Casa 40 0 12", j.world).ok && e.run("place building/Casa 40 0 15", j.world).ok, "predio perto do muro: nao; " + e.message);
        check(!e.run("shift @Casa_2 0 0 -3", j.world).ok, "mover para perto: nao");
        check(e.run("place building/Posto 45 0 9.5", j.world).ok, "posto fica junto do muro: " + e.message);
        check(e.edits.pole_problem(45, 7.9) != "" && e.edits.pole_problem(45, 6.2) == "", "poste em cima do muro: nao");
    });
}
