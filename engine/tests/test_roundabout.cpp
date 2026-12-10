// Balão: a ring of plain roads on a crossing, the roads cut at it; the panel's shortcut to delete a road.
#include "editor.h"
#include "road_graph.h"
#include "road_roundabout.h"
#include "scene.h"
#include "support.h"
#include <cmath>

namespace {

Road straight(const char* name, double x0, double z0, double x1, double z1, double width = 8) {
    Road r;
    r.name = name, r.width = width, r.points = {{x0, z0}, {x1, z1}};
    return r;
}

}  // namespace

void tests_roundabout() {
    test("balao num X: quatro bracos cortados no anel, o anel fechado com a largura da mais larga", [] {
        std::vector<Road> roads = {straight("road_001", -60, 0, 60, 0), straight("road_002", 0, -60, 0, 60, 10), straight("road_003", 100, 0, 140, 0)};
        int next = 4;
        std::string ring;
        check(make_roundabout(roads, 0, 0, 16, next, ring), "devia fazer o balao");
        check(roads.size() == 6 && ring == "road_006" && next == 7, "4 bracos + longe + anel: " + std::to_string(roads.size()) + " " + ring);
        int arms = 0;
        for (const Road& r : roads) {
            if (r.name == ring) {
                check(r.closed && r.points.size() == 8 && r.width == 10, "anel");
                continue;
            }
            for (const RoadPoint& p : r.points) check(std::hypot(p.x, p.z) >= 16 - 1e-6, r.name + " tem ponto dentro do anel");
            if (std::fabs(std::hypot(r.points.front().x, r.points.front().z) - 16) < 1e-6 || std::fabs(std::hypot(r.points.back().x, r.points.back().z) - 16) < 1e-6) arms++;
        }
        check(arms == 4, "bracos tocando o anel: " + std::to_string(arms));
        int far = 6;
        check(!make_roundabout(roads, 300, 300, 16, far, ring), "longe de tudo: nada muda");
        Road loop;  // a loop crossing the circle: one open road, both ends on the ring
        loop.name = "road_001", loop.closed = true;
        for (int k = 0; k < 8; k++) loop.points.push_back({std::cos(k * 0.785398) * 40, std::sin(k * 0.785398) * 40});
        std::vector<Road> one = {loop};
        next = 2;
        check(make_roundabout(one, 40, 0, 16, next, ring) && one.size() == 2 && !one[0].closed, "anel cortado vira uma estrada aberta");
        check(std::fabs(std::hypot(one[0].points.front().x - 40, one[0].points.front().z) - 16) < 1e-6 &&
                  std::fabs(std::hypot(one[0].points.back().x - 40, one[0].points.back().z) - 16) < 1e-6 && one[0].points.size() == 9,
              "pontas no anel, os outros 7 pontos mantidos");
    });

    test("balao no editor: encontros em T no anel, a rede da a volta; desfazer volta tudo", [] {
        Game j;
        j.scripts.run_text("terrain { seed = 5, size = 1024, chunk = 64, height = 10, load_radius = 120 }", "level.lua", j.world);
        j.world.loading = false;
        update_terrain(j.world, true);
        Editor e;
        e.toggle(j.world);
        e.run("road_new street 8 -60 0", j.world), e.run("road_add road_001 60 0", j.world);
        e.run("road_new street 8 0 -60", j.world), e.run("road_add road_002 0 60", j.world);
        const size_t before = e.edits.roads().size();
        e.road_tool = true, e.roundabout = true;  // the mode: a click near the junction makes it
        View v;
        v.target[1] = float(terrain_height(j.world.terrain, 0, 0)), v.distance = 60;
        Controls c;
        const float p[3] = {0, v.target[1], 0};
        v.to_screen(p, 640, 400, c.mouse_x, c.mouse_y);
        c.mouse_x += 20, c.mouse_left = c.mouse_left_down = true;
        std::vector<std::string> out = e.input(j.world, v, c, 0.01f, 640, 400);
        check(out.size() == 1 && out[0].rfind("road_roundabout ", 0) == 0 && out[0].find(" 16.0") != std::string::npos && !e.roundabout,
              out.empty() ? "nada" : out[0]);
        for (const std::string& o : out) e.run(o, j.world);
        check(e.road == "road_005" && e.edits.roads().size() == 5, "anel " + e.road + ", estradas " + std::to_string(e.edits.roads().size()));
        const RoadNetwork& n = *j.world.terrain.roads;
        check(n.junctions.size() == 4, "encontros no anel: " + std::to_string(n.junctions.size()));
        for (const RoadJunction& k : n.junctions) {
            check(std::fabs(std::hypot(k.x, k.z) - 16) < 1.5, "encontro fora do anel");
            double inner = 1e9;  // the asphalt of a junction follows the ring's curve: nothing pokes into the island
            for (size_t i = 0; i + 1 < k.outline.size(); i += 2) inner = std::min(inner, std::hypot(k.outline[i], k.outline[i + 1]));
            check(inner > 16 - 4 - 0.15, "encontro entra na ilha do balao: " + num(inner));
        }
        const RoadGraph g = road_graph(n);
        std::vector<size_t> way = road_route(g, road_nearest_node(g, -60, 0), road_nearest_node(g, 60, 0));
        check(way.size() >= 3, "de ponta a ponta pelo anel");
        e.run("road_ring road_005 24", j.world);  // bigger: the ring and the arm ends move out together
        double cx = 0, cz = 0;
        check(std::fabs(roundabout_radius(*e.edits.road("road_005"), cx, cz) - 24) < 1e-6, "raio novo");
        check(std::fabs(e.edits.road("road_001")->points.back().x + 24) < 1e-6 && j.world.terrain.roads->junctions.size() == 4, "braco acompanha");
        e.run("undo", j.world), e.run("undo", j.world);
        check(e.edits.roads().size() == before && e.edits.road("road_001")->points.size() == 2, "desfazer volta as estradas");
    });

    test("Shift+Delete apaga a estrada escolhida inteira (Delete tira so o ponto); clique direito sem arrastar apaga o ponto", [] {
        Game j;
        j.scripts.run_text("terrain { seed = 5, size = 1024, chunk = 64, height = 10, load_radius = 120 }", "level.lua", j.world);
        j.world.loading = false;
        update_terrain(j.world, true);
        Editor e;
        e.toggle(j.world);
        e.run("road_new street 8 0 0", j.world), e.run("road_add road_001 30 0", j.world), e.run("road_add road_001 60 0", j.world);
        e.road_tool = true;
        View v;
        Controls c;
        c.erase = true;
        std::vector<std::string> out = e.input(j.world, v, c, 0.01f, 640, 400);
        check(out.size() == 1 && out[0] == "road_erase road_001 2", out.empty() ? "nada" : out[0]);
        c.fast = true;
        out = e.input(j.world, v, c, 0.01f, 640, 400);
        check(out.size() == 1 && out[0] == "road_delete road_001", out.empty() ? "nada" : out[0]);
        Controls press, let_go;  // right click on a point (no drag): that point goes; with Shift, the road
        v.target[1] = float(terrain_height(j.world.terrain, 30, 0)), v.target[0] = 30, v.distance = 40;
        const float p[3] = {30, v.target[1] + 0.3f, 0};
        v.to_screen(p, 640, 400, press.mouse_x, press.mouse_y);
        let_go.mouse_x = press.mouse_x, let_go.mouse_y = press.mouse_y, press.mouse_right = true;
        e.input(j.world, v, press, 0.01f, 640, 400);
        out = e.input(j.world, v, let_go, 0.01f, 640, 400);
        check(out.size() == 1 && out[0] == "road_erase road_001 1", out.empty() ? "clique direito: nada" : out[0]);
        press.mouse_dx = 30;  // dragged: it only looked around
        e.input(j.world, v, press, 0.01f, 640, 400);
        out = e.input(j.world, v, let_go, 0.01f, 640, 400);
        check(out.empty(), "arrastar com o direito nao apaga");
    });
}
