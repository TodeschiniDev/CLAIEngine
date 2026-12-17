// Stairs as one piece (archetype{stairs = true}): walked smoothly up and down, on the map of paths, seen as steps.
#include "scene.h"
#include "stairs.h"
#include "support.h"
#include <cmath>

namespace {

// Up toward +z from z = 0 to 5.4 and 3.8 m high, a floor at the top; the walker goes at 5 m/s the way "way" says.
void prepare(Game& j, const std::string& under, double z, double y, int way) {
    j.scripts.run_text(R"(
archetype { name = "flight", stairs = true, under = )" + under + R"( }
behavior("walker", function(self)
  local vx, _, vz = game.velocity(self)
  game.impulse(self, -vx, 0, 5 * )" + std::to_string(way) + R"( - vz)
end)
ground {}
navigation { radius = 0.3, height = 1.8, step_height = 0.4, size = 12, cell = 0.15 }
box { name = "floor", x = 0, y = 3.65, z = 7.4, size = 0.15, fixed = true }
character { name = "walker", x = 0, y = )" + std::to_string(y) + ", z = " + std::to_string(z) + R"(, height = 1.8, radius = 0.3, behavior = "walker" }
)", "stairs.lua", j.world);
    Object o;
    o.name = "flight", o.archetype = "flight", o.movable = false;
    o.half_x = 0.8, o.half_height = 1.9, o.half_z = 2.7, o.origin = {0, 1.9, 2.7};
    add_object(j.world, o);
    Object& f = *find_object(j.world, "floor");
    Object floor = f;
    j.world.to_destroy.push_back("floor"), apply_requests(j.world);
    floor.half_x = 2, floor.half_height = 0.15, floor.half_z = 2, floor.name = "top";
    add_object(j.world, floor);
    j.world.loading = false;
    build_navigation(j.world);
}

}  // namespace

void tests_stairs() {
    test("escada: subir correndo nao perde velocidade nem sai do chao", [] {
        for (const char* under : {"0", "0.45"}) {
            Game j;
            prepare(j, under, -2, 0.95, 1);
            const uint32_t b = find_object(j.world, "walker")->body;
            double least = 99;
            int air = 0;
            for (int i = 0; i < 180 && j.world.physics.position(b).z < 6.5; i++) {
                step_once(j);
                const Vector3 p = j.world.physics.position(b);
                if (p.z < 0.5 || p.z > 5) continue;
                least = std::min(least, j.world.physics.velocity(b).z), air += !j.world.physics.grounded(b, 0.9);
                check(std::fabs(p.y - 0.9 - 3.8 * p.z / 5.4) < 0.2, "longe dos degraus: z " + num(p.z) + " y " + num(p.y));
            }
            const Vector3 p = j.world.physics.position(b);
            check(p.y > 4.5 && least > 2.5 && air == 0, "y " + num(p.y) + ", menor velocidade " + num(least) + ", no ar " + std::to_string(air));
        }
    });
    test("escada: o mapa de caminhos sobe; desenhada em degraus", [] {
        Game j;
        prepare(j, "0.45", -2, 0.95, 0);
        const std::string path = respond(j, "path walker 0 3.8 7");
        check(contains(path, "7.00"), path);
        check(stair_steps(1.9) == 20, "degraus: " + std::to_string(stair_steps(1.9)));
        double middle[3], half[3];
        stair_step({0.8, 1.9, 2.7, 0.45}, 19, middle, half);
        check(std::fabs(middle[1] + half[1] - 1.9) < 1e-9 && std::fabs(middle[2] + half[2] - 2.7) < 1e-9, "ultimo degrau fora do alto");
    });
}
