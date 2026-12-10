// The roads' textures (REQ-01): repeated in meters of the world, without any file (the coordinates only).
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
        const Vertex &first = road.vertices.front(), &last = road.vertices[road.vertices.size() - 5];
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
}
