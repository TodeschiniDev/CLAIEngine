// Where roads meet: crossings (X) and ends on another road (T) become junctions; the street map and its routes.
#include "editor.h"
#include "road_graph.h"
#include "scene.h"
#include "support.h"
#include <cmath>

namespace {

// Two straight roads on hilly ground: the first along x, the second along z from z0 to z1.
const RoadNetwork& two_roads(Game& j, Editor& e, double z0, double z1) {
    j.scripts.run_text("terrain { seed = 5, size = 1024, chunk = 64, height = 40, load_radius = 120 }", "level.lua", j.world);
    j.world.loading = false;
    update_terrain(j.world, true);
    e.toggle(j.world);
    e.run("road_new street 8 -60 0", j.world), e.run("road_add road_001 60 0", j.world);
    e.run("road_new street 8 0 " + num(z0), j.world), e.run("road_add road_002 0 " + num(z1), j.world);
    return *j.world.terrain.roads;
}

double height_near(const RoadShape& s, double x, double z) {
    size_t best = 0;
    for (size_t k = 1; k < s.x.size(); k++)
        if (std::hypot(s.x[k] - x, s.z[k] - z) < std::hypot(s.x[best] - x, s.z[best] - z)) best = k;
    return s.y[best];
}

}  // namespace

void tests_junctions() {
    test("cruzamento X: um encontro, quatro bracos, plano na altura dele, faixas cortadas", [] {
        Game j;
        Editor e;
        const RoadNetwork& n = two_roads(j, e, -60, 60);
        check(n.junctions.size() == 1, std::to_string(n.junctions.size()) + " encontros");
        const RoadJunction& x = n.junctions.at(0);
        check(std::hypot(x.x, x.z) < 0.5 && x.on.size() == 2, "no meio: " + num(x.x) + " " + num(x.z));
        check(x.outline.size() == 4 * 7 * 2, "contorno de 4 bracos: " + std::to_string(x.outline.size()));
        check(std::fabs(terrain_height(j.world.terrain, 0, 0) - x.y) < 1e-6 && std::fabs(terrain_height(j.world.terrain, 5, 5) - x.y) < 1e-6, "chao plano");
        for (const RoadShape& s : n.roads) check(std::fabs(height_near(s, 0, 0) - x.y) < 1e-9, s.name + " na altura do encontro");
        size_t cut = 0;
        for (uint8_t c : n.roads[0].cut) cut += c;
        check(cut >= 10 && cut <= 14, "faixa cortada em " + std::to_string(cut) + " m");
        check(on_road(n, 5, 5) && !on_road(n, 7, 7), "esquina e asfalto; fora dela, nao");
    });
    test("cruzamento T: ponta perto da outra estrada vira encontro de tres bracos; longe, nada", [] {
        Game j;
        Editor e;
        const RoadNetwork& t = two_roads(j, e, -60, -2);
        check(t.junctions.size() == 1 && t.junctions[0].outline.size() == 3 * 7 * 2 && std::fabs(t.junctions[0].z) < 0.5,
              std::to_string(t.junctions.size()) + " encontros");
        Game k;
        Editor f;
        check(two_roads(k, f, -60, -10).junctions.empty(), "a 10 m: sem encontro");
    });
    test("rede de ruas: X tem 5 nos e 4 trechos; caminho de uma ponta a outra passa pelo encontro", [] {
        Game j;
        Editor e;
        const RoadGraph g = road_graph(two_roads(j, e, -60, 60));
        check(g.nodes.size() == 5 && g.edges.size() == 4 && g.nodes[0].junction, std::to_string(g.nodes.size()) + " nos, " + std::to_string(g.edges.size()) + " trechos");
        const size_t west = road_nearest_node(g, -60, 0), north = road_nearest_node(g, 0, 60);
        const std::vector<size_t> way = road_route(g, west, north);
        check(way.size() == 3 && way[1] == 0, "caminho de " + std::to_string(way.size()) + " nos");
        double length = 0;
        for (const RoadGraph::Edge& d : g.edges) length += d.length;
        check(std::fabs(length - 240) < 2, "comprimento " + num(length));
    });
}
