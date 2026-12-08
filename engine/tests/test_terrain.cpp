// Terrain tests: generated heights, chunks streaming around the focus, determinism with rewind, photo.
#include "support.h"
#include <cmath>

namespace {

// A ball that the tests move around the island (the focus of the chunk loading).
const char* ISLAND = R"(
seed(4)
terrain { seed = 11, size = 1024, chunk = 64, height = 40, load_radius = 150, loads_per_step = 2,
          focus = "walker", trees = 10, rocks = 5 }
sphere { name = "walker", x = 0, y = 60, z = 0, radius = 0.4 }
sphere { name = "ball", x = 3, y = 60, z = 2, radius = 0.5 }
)";

void prepare(Game& j) {
    j.scripts.run_text(ISLAND, "island.lua", j.world);
    j.world.loading = false;
    update_terrain(j.world, true);
}

void advance(Game& j, int n) {
    for (int i = 0; i < n; i++) step_once(j);
}

// Walks the focus in a straight line (like a player would), a little each step.
void walk(Game& j, double vx, double vz, int steps) {
    for (int i = 0; i < steps; i++) {
        Object* w = find_object(j.world, "walker");
        Vector3 p = j.world.physics.position(w->body);
        j.world.physics.place(w->body, {p.x + vx / 60, terrain_height(j.world.terrain, p.x, p.z) + 3, p.z + vz / 60});
        step_once(j);
    }
}

}  // namespace

uint64_t fingerprint_terrain() {
    Game j;
    prepare(j);
    walk(j, 30, 12, 900);
    return fingerprint(j.world);
}

void tests_terrain() {
    test("terreno: ilha alta no meio, mar na borda, mesma altura sempre", [] {
        TerrainConfig c;
        c.seed = 11, c.size = 1024, c.height = 40;
        check(terrain_height(c, 0, 0) > 2 && terrain_height(c, 500, 0) < 0, "forma da ilha");
        check(terrain_height(c, 123.4, -56.7) == terrain_height(c, 123.4, -56.7), "altura muda");
        auto a = chunk_props(c, 1, -2), b = chunk_props(c, 1, -2);
        check(a.size() == b.size() && (a.empty() || a[0].x == b[0].x), "props mudam");
        for (const PropPlan& p : a) check(p.y >= 1.5, "prop na praia ou no mar");
    });
    test("pedacos perto do foco existem; ao andar, os de tras somem e os da frente nascem", [] {
        Game j;
        prepare(j);
        const size_t start = j.world.state.chunks.size();
        check(start > 10 && start < 40, "pedacos no comeco: " + std::to_string(start));
        walk(j, 40, 0, 600);  // 400 m para o leste
        bool east = true;
        for (const LoadedChunk& c : j.world.state.chunks) east = east && (c.cx + 0.5) * 64 > 400 - 150 - 64;
        check(east, "ficou pedaco longe, para tras");
        check(j.world.state.next_body < 3000, "corpos nao reaproveitados: " + std::to_string(j.world.state.next_body));
    });
    test("bola cai e para em cima do chao gerado", [] {
        Game j;
        prepare(j);
        advance(j, 400);
        Vector3 p = j.world.physics.position(find_object(j.world, "ball")->body);
        const double ground = terrain_height(j.world.terrain, p.x, p.z);
        check(p.y > ground && p.y < ground + 1.2, "bola em y=" + num(p.y) + ", chao em " + num(ground));
    });
    test("andar e voltar no tempo repete igual (pedacos recriados)", [] {
        Game a, b;
        prepare(a), prepare(b);
        walk(a, 30, 12, 600);
        walk(b, 30, 12, 250);
        Snapshot f = snapshot(b.world);
        walk(b, -20, 5, 200);  // vai para outro lado
        restore(b.world, f);
        walk(b, 30, 12, 350);
        check(fingerprint(a.world) == fingerprint(b.world), "voltar no tempo mudou o terreno ou a fisica");
    });
}
