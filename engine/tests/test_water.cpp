// Water: a character walking into the sea stops with the water at its waist, and slides along the shore.
#include "editor.h"
#include "scene.h"
#include "support.h"
#include "water.h"
#include <cmath>
#include <filesystem>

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

    test("editor: 'Jogador aqui' traz o jogador para o chao no meio da tela", [] {
        Game j;
        j.scripts.run_text(R"(
terrain { seed = 5, size = 1024, chunk = 64, height = 10, load_radius = 120, loads_per_step = 1, focus = "p" }
character { name = "p", x = 0, y = game.ground_height(0, 0) + 1.2, z = 0, height = 1.8, radius = 0.3 }
camera { follow = "p" }
)", "level.lua", j.world);
        update_terrain(j.world, true);
        j.world.loading = false;
        Editor e;
        e.toggle(j.world);
        View v;
        v.target[0] = 120, v.target[2] = -80, v.target[1] = float(terrain_height(j.world.terrain, 120, -80)), v.distance = 20;
        e.input(j.world, v, Controls{}, 0.0f, 640, 400);
        check(e.run("player_here", j.world).ok, e.message);
        const Vector3 p = j.world.physics.position(j.world.state.objects[0].body);
        check(std::hypot(p.x - 120, p.z + 80) < 3 && p.y > terrain_height(j.world.terrain, p.x, p.z), "jogador em " + num(p.x) + " " + num(p.z));
        v.target[0] = -400, v.target[2] = 300, v.target[1] = float(terrain_height(j.world.terrain, -400, 300));  // far: no ground loaded there yet
        e.player_pick = true;  // the button, then a click on the ground (the middle of the picture)
        Controls click;
        click.mouse_left_down = click.mouse_left = true, click.mouse_x = 320, click.mouse_y = 200;
        const std::vector<std::string> todo = e.input(j.world, v, click, 0.0f, 640, 400);
        check(todo.size() == 1 && todo[0].rfind("player_at ", 0) == 0 && !e.player_pick, "o clique leva o jogador");
        for (const std::string& command : todo) check(e.run(command, j.world).ok, e.message);
        e.toggle(j.world);  // Tab: back to the game
        for (int i = 0; i < 180; i++) step(j.scripts, j.world);
        const Vector3 q = j.world.physics.position(j.world.state.objects[0].body);
        check(std::hypot(q.x + 400, q.z - 300) < 3 && q.y > terrain_height(j.world.terrain, q.x, q.z), "longe: jogador em " + num(q.x) + " " + num(q.y) + " " + num(q.z));
    });

    test("editor: 'Jogador aqui' fica guardado ao abrir o jogo de novo, ate 'Inicio normal'", [] {
        const std::string folder = (std::filesystem::temp_directory_path() / "clai_player_start").string();
        std::filesystem::create_directories(folder);
        auto open = [](Game& j) {  // a new opening of the game: the level puts the player at (0, 0)
            j.scripts.run_text(R"(
character { name = "p", x = 0, y = 1, z = 0, height = 1.8, radius = 0.3 }
camera { follow = "p" }
)", "level.lua", j.world);
        };
        Game j;
        open(j);
        Editor e;
        e.folder = folder;
        check(e.run("player_at 30 0 -20", j.world).ok, e.message);
        Game again;
        open(again);
        Editor f;
        f.folder = folder;
        f.player_start(again.world);  // what the window does when it opens
        const Vector3 p = again.world.physics.position(again.world.state.objects[0].body);
        check(std::hypot(p.x - 30, p.z + 20) < 0.1, "reaberto: jogador em " + num(p.x) + " " + num(p.z));
        check(f.run("player_reset", again.world).ok && !std::filesystem::exists(folder + "/player_start.txt"), f.message);
        Game third;
        open(third);
        Editor g;
        g.folder = folder;
        g.player_start(third.world);
        const Vector3 q = third.world.physics.position(third.world.state.objects[0].body);
        check(!g.player_moved && std::hypot(q.x, q.z) < 0.1, "inicio normal: " + num(q.x) + " " + num(q.z));
        std::filesystem::remove_all(folder);
    });
}
