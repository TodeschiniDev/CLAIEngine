// Where roads meet: crossings (X) and ends on another road (T) become junctions; the street map and its routes.
#include "editor.h"
#include "road_graph.h"
#include "scene.h"
#include "support.h"
#include "terrain_draw.h"
#include <algorithm>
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
    test("estradas vizinhas: o barranco de uma nao levanta o asfalto da outra", [] {
        Game j;
        Editor e;
        two_roads(j, e, 0, 0);  // the second one moves away: 10 to 30 m from the first
        e.run("road_move road_002 0 -60 10", j.world), e.run("road_move road_002 1 60 30", j.world);
        check(j.world.terrain.roads->junctions.empty(), "sem encontro");
        const RoadShape& a = j.world.terrain.roads->roads[0];
        double worst = 0;
        for (size_t k = 0; k < a.x.size(); k++) worst = std::max(worst, std::fabs(terrain_height(j.world.terrain, a.x[k], a.z[k]) - a.y[k]));
        check(worst < 1e-9, "asfalto mexido em " + num(worst) + " m");
    });
    test("morro com X e T na mesma estrada: nenhuma estrada sobe mais que o seu maximo (sem degrau)", [] {
        double worst = 0;
        std::string where;
        for (int place = 0; place < 6; place++) {
            Game j;
            Editor e;
            const double ox = -300 + place * 120.0, oz = 150 - place * 70.0;
            auto at = [&](double x, double z) { return num(ox + x) + " " + num(oz + z); };
            j.scripts.run_text("terrain { seed = 5, size = 1024, chunk = 64, height = 40, load_radius = 120 }", "level.lua", j.world);
            j.world.loading = false;
            update_terrain(j.world, true);
            e.toggle(j.world);
            e.run("road_new street 8 " + at(-60, 0), j.world), e.run("road_add road_001 " + at(60, 0), j.world);
            e.run("road_new street 8 " + at(0, -60), j.world), e.run("road_add road_002 " + at(0, 60), j.world);
            e.run("road_new street 8 " + at(-50, 22), j.world), e.run("road_add road_003 " + at(-3, 22), j.world);
            for (const RoadShape& s : j.world.terrain.roads->roads)
                for (size_t k = 1; k < s.x.size(); k++) {
                    const double step = std::hypot(s.x[k] - s.x[k - 1], s.z[k] - s.z[k - 1]);
                    const double over = std::fabs(s.y[k] - s.y[k - 1]) - s.climb * std::max(1.0, step);
                    if (over > worst) worst = over, where = s.name + " no lugar " + std::to_string(place);
                }
        }
        check(worst < 1e-6, "degrau de " + num(worst) + " m em " + where);
    });
    test("estrada fechada: a emenda nao abre (as bordas do comeco e do fim coincidem)", [] {
        Game j;
        Editor e;
        two_roads(j, e, -60, 60);
        e.run("road_new street 8 100 100", j.world), e.run("road_add road_003 160 100", j.world), e.run("road_add road_003 130 150", j.world);
        e.run("road_close road_003 on", j.world);
        const Mesh m = road_mesh_from(j.world.terrain.roads->roads.at(2), j.world.terrain);
        double gap = 0;
        const size_t last = j.world.terrain.roads->roads.at(2).x.size() * 5 - 5;  // the strip's last line (cuts come after)
        for (size_t c = 0; c < 5; c++)
            gap = std::max(gap, double(std::hypot(m.vertices[c].pos[0] - m.vertices[last + c].pos[0],
                                                  m.vertices[c].pos[2] - m.vertices[last + c].pos[2])));
        check(gap < 1e-3, "emenda aberta em " + num(gap) + " m");
    });
    test("estrada fechada e continuar pelo comeco: anel volta ao inicio, arquivo guarda, rede da a volta", [] {
        Game j;
        Editor e;
        two_roads(j, e, -60, 60);
        e.run("road_new street 8 -30 -30", j.world), e.run("road_add road_003 30 -30", j.world), e.run("road_add road_003 30 30", j.world);
        check(e.run("road_add road_003 -30 30 start", j.world).ok && e.edits.road("road_003")->points[0].x == -30 &&
                  e.edits.road("road_003")->points[0].z == 30, "ponto antes do primeiro");
        check(e.run("road_close road_003 on", j.world).ok, "fechou");
        const RoadNetwork& n = *j.world.terrain.roads;
        const RoadShape& ring = n.roads[2];
        check(ring.closed && std::hypot(ring.x.back() - ring.x.front(), ring.z.back() - ring.z.front()) < 0.05, "volta ao inicio");
        Road back;
        check(read_road(write_road(*e.edits.road("road_003")), back).empty() && back.closed, "arquivo guarda o fechado");
        check(n.junctions.size() == 5, std::to_string(n.junctions.size()) + " encontros (1 no meio, 4 no anel)");
        const RoadGraph g = road_graph(n);
        size_t ring_edges = 0;
        for (const RoadGraph::Edge& d : g.edges) ring_edges += d.road == 2;
        check(ring_edges == 4, "anel em " + std::to_string(ring_edges) + " trechos");
    });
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
        const Mesh strip = road_mesh_from(n.roads[0], j.world.terrain), top = junction_mesh_from(x, j.world.terrain);
        bool above = true;
        for (const Vertex& v : strip.vertices) above = above && v.pos[1] >= terrain_height(j.world.terrain, v.pos[0], v.pos[2]) + 0.04;
        for (const Vertex& v : top.vertices) above = above && v.pos[1] >= x.y + 0.08;
        check(above, "faixa sobre o chao, encontro sobre a faixa");
        check(on_road(n, 5, 5) && on_road(n, 7, 7) && !on_road(n, 12, 12), "esquina, asfalto e calcada; fora dela, nao");
    });
    test("cruzamento T: faixas que se encostam viram encontro de tres bracos, a ponta vai ao meio; longe, nada", [] {
        Game j;
        Editor e;
        const RoadNetwork& t = two_roads(j, e, -60, -7);
        check(t.junctions.size() == 1 && std::fabs(t.junctions[0].z) < 0.5, std::to_string(t.junctions.size()) + " encontros");
        double top = -1e9;  // the side with no arm follows the road's own edge (z = +4), no corner sticking out
        for (size_t i = 1; i < t.junctions[0].outline.size(); i += 2) top = std::max(top, t.junctions[0].outline[i]);
        check(std::fabs(top - 4) < 0.05, "lado sem braco na borda da estrada: " + num(top));
        check(std::fabs(t.roads[1].z.back()) < 1e-9, "a ponta chega ao meio do encontro");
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
