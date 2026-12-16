// The roads' textures (REQ-01): repeated in meters of the world, without any file (the coordinates only).
#include "drape.h"
#include "editor.h"
#include "scene.h"
#include "support.h"
#include "terrain_draw.h"
#include <cmath>

void tests_road_look() {
    test("ruas com textura: asfalto a cada 4 m ao longo da rua; calcada no chao e meio-fio em pe", [] {
        Game j;
        j.scripts.run_text("terrain { seed = 5, size = 1024, chunk = 64, height = 10, load_radius = 120 }", "level.lua", j.world);
        j.world.loading = false;
        update_terrain(j.world, true);
        Editor e;
        e.toggle(j.world);
        e.run("road_new street 8 -60 0", j.world), e.run("road_add road_001 60 0", j.world);
        const RoadNetwork& n = *j.world.terrain.roads;
        const Mesh road = road_mesh_from(n.roads.at(0), j.world.terrain, 7);
        const Vertex &first = road.vertices.front(), &last = road.vertices[j.world.terrain.roads->roads[0].x.size() * 5 - 5];
        const double length = std::hypot(last.pos[0] - first.pos[0], last.pos[2] - first.pos[2]);
        check(road.texture == 7 && std::fabs((last.uv[1] - first.uv[1]) * 4 - length) < 0.5 && first.color[0] == 1,
              "ao longo: " + num(last.uv[1] - first.uv[1]) + " para " + num(length) + " m");
        check(std::fabs((road.vertices[4].uv[0] - first.uv[0]) * 4 - 8) < 1e-3, "atravessando: 8 m");
        const Mesh tops = walk_mesh_from(n, true, 3), faces = walk_mesh_from(n, false, 4), all = walk_mesh_from(n);
        check(!tops.vertices.empty() && !faces.vertices.empty() && all.vertices.size() == tops.vertices.size(),
              "calcada " + num(tops.vertices.size()) + ", meio-fio " + num(faces.vertices.size()));
        double low = 2, high = -1;
        for (const Vertex& v : faces.vertices) low = std::fmin(low, v.uv[1]), high = std::fmax(high, v.uv[1]);
        check(low >= 0.45 && high <= 1.001, "meio-fio na metade de baixo da imagem: " + num(low) + " a " + num(high));
        // Cut by chunk (64 m): every triangle kept once, each in the chunk its middle is in.
        size_t triangles = 0;
        bool inside = true;
        for (const auto& [chunk, piece] : split_by_chunk(road, 64)) {
            triangles += piece.indices.size() / 3;
            for (size_t t = 0; t + 2 < piece.indices.size(); t += 3) {
                double x = 0;
                for (int k = 0; k < 3; k++) x += piece.vertices[piece.indices[t + k]].pos[0] / 3;
                inside = inside && std::floor(x / 64) == chunk.first && piece.texture == 7;
            }
        }
        check(triangles == road.indices.size() / 3 && inside, "pedacos: " + num(triangles) + " triangulos");
    });
    test("estrada em curva fechada na ladeira: o chao nunca passa por cima dela (defeito do dono, 15/12/2026)", [] {
        Game j;
        j.scripts.run_text("terrain { seed = 5, size = 1024, chunk = 64, height = 200, load_radius = 120 }", "level.lua", j.world);
        j.world.loading = false;
        update_terrain(j.world, true);
        Editor e;
        e.toggle(j.world);
        double worst = -1;
        for (int place = 0; place < 4; place++) {
            const double x = -200 + place * 110.0, z = 120 - place * 80.0;
            const std::string road = "road_00" + std::to_string(place + 1);
            e.run("road_new dirt 5 " + num(x) + " " + num(z), j.world), e.run("road_climb " + road + " 25", j.world);
            for (auto [dx, dz] : {std::pair{6, 24}, std::pair{1, 28}, std::pair{-20, 30}, std::pair{-33, 52}, std::pair{-25, 63}})
                e.run("road_add " + road + " " + num(x + dx) + " " + num(z + dz), j.world);
            const Mesh m = road_mesh_from(j.world.terrain.roads->roads.at(size_t(place)), j.world.terrain);
            for (size_t t = 0; t + 2 < m.indices.size(); t += 3)
                for (int a = 0; a <= 3; a++)
                    for (int b = 0; a + b <= 3; b++) {
                        double p[3];
                        for (int i = 0; i < 3; i++)
                            p[i] = (m.vertices[m.indices[t]].pos[i] * double(a) + m.vertices[m.indices[t + 1]].pos[i] * double(b) + m.vertices[m.indices[t + 2]].pos[i] * double(3 - a - b)) / 3;
                        worst = std::fmax(worst, drawn_height(j.world.terrain, p[0], p[2]) - p[1]);
                    }
        }
        check(worst < 0, "chao " + num(worst) + " m acima da estrada");
    });
    test("curva que sobe: o barranco por dentro dela nao tem dentes (foto do dono, 15/12/2026)", [] {
        Game j;
        j.scripts.run_text("terrain { seed = 5, size = 1024, chunk = 64, height = 250, load_radius = 120 }", "level.lua", j.world);
        j.world.loading = false;
        update_terrain(j.world, true);
        Editor e;
        e.toggle(j.world);
        e.run("road_new dirt 5 0 0", j.world), e.run("road_climb road_001 25", j.world), e.run("road_bank road_001 3", j.world);
        for (const char* p : {"30 0", "45 12", "45 28", "30 40", "0 40"}) e.run(std::string("road_add road_001 ") + p, j.world);
        double worst = 0, at = 0;
        for (double x = 0; x <= 30; x += 1)  // across the middle of the U, in steps of 5 cm
            for (double z = 5; z < 35; z += 0.05) {
                const double jump = std::fabs(terrain_height(j.world.terrain, x, z + 0.05) - terrain_height(j.world.terrain, x, z));
                if (jump > worst) worst = jump, at = x;
            }
        double bend = 0;  // the ridge between the two arms: how much the slope turns in 1 m (it was 0.91)
        for (double x = 5; x <= 30; x += 0.5)
            for (double z = 14; z <= 26; z += 0.5) {
                auto h = [&](double zz) { return terrain_height(j.world.terrain, x, zz); };
                bend = std::max(bend, std::fabs(h(z - 1) - 2 * h(z) + h(z + 1)));
            }
        check(bend < 0.2, "quina de " + num(bend));
        check(worst < 0.06, "degrau de " + num(worst) + " m em x " + num(at));
    });
}
