// Sidewalks: a raised band on both sides of streets, around junction corners, never over the asphalt; the
// player walks up the curb.
#include "editor.h"
#include "road_walk.h"
#include "scene.h"
#include "support.h"
#include <algorithm>
#include <cmath>

namespace {

// Distance from x, z to the nearest middle line sample of the network's roads, and that road's half width.
double to_middle(const RoadNetwork& n, double x, double z, double& half) {
    double best = 1e30;
    for (const RoadShape& s : n.roads)
        for (size_t k = 0; k + 1 < s.x.size(); k++) {
            const double dx = s.x[k + 1] - s.x[k], dz = s.z[k + 1] - s.z[k], l2 = dx * dx + dz * dz;
            const double t = l2 > 0 ? std::clamp(((x - s.x[k]) * dx + (z - s.z[k]) * dz) / l2, 0.0, 1.0) : 0;
            if (const double d = std::hypot(s.x[k] + dx * t - x, s.z[k] + dz * t - z); d < best) best = d, half = s.half;
        }
    return best;
}

void level(Game& j) {
    j.scripts.run_text(R"(
terrain { seed = 5, size = 1024, chunk = 64, height = 10, load_radius = 150, focus = "p" }
character { name = "p", x = 0, y = game.ground_height(0, 0) + 1.2, z = -20, height = 1.8, radius = 0.3, behavior = "walk" }
behavior("walk", function(self)
  local vx, _, vz = game.velocity(self)
  game.impulse(self, game.value(self, "dx", 0) - vx, 0, game.value(self, "dz", 0) - vz)
end)
)", "level.lua", j.world);
    update_terrain(j.world, true);
    j.world.loading = false;
}

}  // namespace

void tests_sidewalk() {
    test("calcada: rua tem 2 m dos dois lados, 15 cm acima; rodovia nao; nada sobre o asfalto, contorna a esquina", [] {
        Game j;
        level(j);
        Editor e;
        e.toggle(j.world);
        e.run("road_new street 8 -60 0", j.world), e.run("road_add road_001 60 0", j.world);
        e.run("road_new street 8 0 -60", j.world), e.run("road_add road_002 0 60", j.world);
        e.run("road_new highway 10 -60 200", j.world), e.run("road_add road_003 60 200", j.world);
        const RoadNetwork& n = *j.world.terrain.roads;
        check(!n.walk.empty() && n.walk.size() % 9 == 0, "triangulos de calcada");
        bool over_asphalt = false, highway = false, corner = false, height_ok = true;
        for (size_t t = 0; t < n.walk.size(); t += 9) {
            const double x = (n.walk[t] + n.walk[t + 3] + n.walk[t + 6]) / 3, z = (n.walk[t + 2] + n.walk[t + 5] + n.walk[t + 8]) / 3;
            double half = 0;
            const double d = to_middle(n, x, z, half);
            over_asphalt = over_asphalt || d < half - 0.01;
            highway = highway || z > 150;
            corner = corner || (std::hypot(x - 6, z - 6) < 1.5);
            for (int c = 0; c < 3; c++)
                if (const double top = n.walk[t + c * 3 + 1]; top > n.junctions[0].y + ROAD_CURB + 0.01 && std::hypot(x, z) < 20) height_ok = false;
        }
        check(!over_asphalt, "calcada em cima do asfalto");
        bool down = false;  // the physics sees only fronts: every lying triangle faces up
        for (const std::vector<float>* list : {&n.walk, &n.walk_solid})
            for (size_t t = 0; t < list->size(); t += 9) {
                const float* q = list->data() + t;
                const float ux = q[3] - q[0], uy = q[4] - q[1], uz = q[5] - q[2], vx = q[6] - q[0], vy = q[7] - q[1], vz = q[8] - q[2];
                const float ny = uz * vx - ux * vz, len = std::sqrt((uy * vz - uz * vy) * (uy * vz - uz * vy) + ny * ny + (ux * vy - uy * vx) * (ux * vy - uy * vx));
                down = down || ny < -0.05f * len;
            }
        check(!down, "triangulo de calcada virado para baixo (a fisica nao o ve)");
        check(!highway, "rodovia sem calcada");
        check(corner, "calcada contornando a esquina");
        check(height_ok, "calcada no maximo 15 cm acima do encontro");
        check(on_road(n, 0, 5.5) && !on_road(n, 30, 7.5), "chao plano e sem arvores ate a calcada + acostamento");
        e.run("road_sidewalk road_001 0", j.world);  // this road without: nothing along it away from the junction
        bool along = false;
        for (size_t t = 0; t < j.world.terrain.roads->walk.size(); t += 9)
            along = along || std::fabs(j.world.terrain.roads->walk[t]) > 20;
        check(!along, "road_sidewalk 0 tira a calcada");
        Road back;
        check(read_road(write_road(*e.edits.road("road_001")), back).empty() && back.sidewalk == 0, "arquivo guarda a calcada");
    });

    test("calcada: o jogador anda da rua e sobe o meio-fio, dos dois lados", [] {
      for (const double way : {1.0, -1.0}) {
        Game j;
        level(j);
        Editor e;
        e.toggle(j.world);
        e.run("road_new street 8 -60 -20", j.world), e.run("road_add road_001 60 -20", j.world);
        update_terrain(j.world, true);
        const uint32_t body = j.world.state.objects[0].body;
        j.world.physics.place(body, {0, terrain_height(j.world.terrain, 0, -20) + 1.0, -20});
        for (int i = 0; i < 60; i++) step(j.scripts, j.world);
        const double road = j.world.physics.position(body).y;
        j.world.state.objects[0].values["dz"] = {false, 6 * way, ""};
        double highest = road;
        for (int i = 0; i < 45; i++) step(j.scripts, j.world), highest = std::max(highest, j.world.physics.position(body).y);  // 4.5 m
        j.world.state.objects[0].values["dz"] = {false, 0, ""};
        for (int i = 0; i < 60; i++) step(j.scripts, j.world);
        const Vector3 p = j.world.physics.position(body);
        check(highest - road < ROAD_CURB + 0.05, "pulo no meio-fio: " + num(highest - road));
        check(std::fabs(p.z + 20 - way * 4.6) < 0.7, "parou no meio-fio ou passou: z " + num(p.z));
        check(std::fabs(p.y - road - ROAD_CURB) < 0.05, "subiu 15 cm: " + num(p.y - road));
      }
    });
}
