// Bumps: running into a curb climbs it instead of hopping; a jump is still a jump.
#include "scene.h"
#include "support.h"
#include <algorithm>
#include <cmath>

void tests_bumps() {
    auto run = [](bool jump, double& top, double& last_x) {
        Game j;
        j.scripts.run_text(R"(
ground { name = "g" }
box { name = "curb", x = 8, y = -4.85, z = 0, size = 5, fixed = true }
character { name = "p", x = 0, y = 1, z = 0, height = 1.8, radius = 0.3, behavior = "run" }
behavior("run", function(self)
  local vx, _, vz = game.velocity(self)
  game.impulse(self, 6 - vx, 0, -vz)
end)
)", "level.lua", j.world);
        j.world.loading = false;
        const Object& p = j.world.state.objects[2];
        for (int i = 0; i < 60; i++) step(j.scripts, j.world);  // settles on the ground
        top = -1;
        for (int i = 0; i < 90; i++) {
            if (jump && i == 0) j.world.physics.impulse(p.body, {0, 5.5, 0});
            step(j.scripts, j.world);
            const Vector3 q = j.world.physics.position(p.body);
            if (jump || (q.x > 3.3 && q.x < 7)) top = std::max(top, q.y - p.half_height - (q.x > 3.3 ? 0.15 : 0));  // feet over what is under them
            last_x = q.x;
        }
    };
    test("degrau: correndo contra um meio-fio de 15 cm, sobe sem pulinho; o pulo continua pulo", [&] {
        double top = 0, x = 0;
        run(false, top, x);
        check(x > 8 && top < 0.2, "meio-fio: passou ate x " + num(x) + ", pes a " + num(top) + " m acima dele");
        double jump_top = 0;
        run(true, jump_top, x);
        check(jump_top > 1, "pulo: pes a " + num(jump_top) + " m");
    });
}
