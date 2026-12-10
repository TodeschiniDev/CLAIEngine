// Water: a character walking into the sea stops with the water at its waist, and slides along the shore.
#include "scene.h"
#include "support.h"
#include "water.h"
#include <cmath>

void tests_water() {
    test("agua: andando para o mar, o personagem para com a agua na cintura; de lado, desliza pela praia", [] {
        Game j;
        j.scripts.run_text(R"(
terrain { seed = 5, size = 1024, chunk = 64, height = 10, load_radius = 200, focus = "p" }
character { name = "p", x = 300, y = game.ground_height(300, 0) + 1.2, z = 0, height = 1.8, radius = 0.3, behavior = "walk" }
behavior("walk", function(self)
  local vx, _, vz = game.velocity(self)
  game.impulse(self, game.value(self, "dx", 6) - vx, 0, game.value(self, "dz", 0) - vz)
end)
)", "level.lua", j.world);
        update_terrain(j.world, true);
        j.world.loading = false;
        const uint32_t body = j.world.state.objects[0].body;
        for (int i = 0; i < 60 * 40; i++) step(j.scripts, j.world);  // 40 s east: would be 240 m further
        const Vector3 p = j.world.physics.position(body);
        const double depth = water_depth(j.world, p.x, p.z);
        check(depth > 0.3 && depth <= 0.95 && p.y > -1, "parou na agua ate a cintura: " + num(depth) + " m em x " + num(p.x));
        j.world.state.objects[0].values["dx"] = {false, 0, ""}, j.world.state.objects[0].values["dz"] = {false, 6, ""};
        for (int i = 0; i < 60 * 3; i++) step(j.scripts, j.world);  // along the shore
        const Vector3 q = j.world.physics.position(body);
        check(q.z > p.z + 5 && water_depth(j.world, q.x, q.z) <= 0.95, "desliza pela praia: z " + num(q.z - p.z));
    });
}
