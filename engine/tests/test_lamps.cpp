// Night: the sky by the hour, lamps on the pieces, how lit a place is, and the light on screen stopped by walls.
#include "lamps.h"
#include "scene.h"
#include "support.h"
#include <cmath>

Video& shared_test_video();  // test_graphics.cpp

namespace {

std::unique_ptr<Game> yard(const std::string& more, double hour = 23) {
    auto j = std::make_unique<Game>();
    j->scripts.run_text("ground {}\ndaylight { hour = " + std::to_string(hour) + " }\n"
                        "archetype { name = 'post', visual = 'none.glb' }\n"
                        "lamp { archetype = 'post', y = 4, z = 1, range = 10, angle = 60, off = 'broken' }\n" + more, "level.lua", j->world);
    j->world.loading = false;
    return j;
}
const char* POST = "box { name = 'lamp', x = 0, y = 2, z = -1, size = 4, fixed = true, archetype = 'post' }\n";

}  // namespace

void tests_lamps() {
    test("hora do dia: meio-dia claro, noite escura com lua; a hora anda e da a volta", [] {
        check(sky_at(12).sun > 0.6 && !sky_at(12).night && sky_at(23).night && sky_at(23).sun < 0.3 && sky_at(23).sky[0] < 0.1, "claro e escuro");
        for (double h = 0; h < 24; h += 0.1) {
            const SkyNow a = sky_at(h), b = sky_at(h + 0.1 < 24 ? h + 0.1 : 0);
            check(std::fabs(a.sun - b.sun) < 0.06 && std::fabs(a.sky[0] - b.sky[0]) < 0.06, "salto no ceu as " + num(h));
            check(a.way[1] > 0.1, "o sol mergulhou as " + num(h));
            if (std::fabs(a.way[0] - b.way[0]) > 0.1) check(a.sun < 0.08, "o sol pulou aceso as " + num(h));
        }
        Game j;
        j.scripts.run_text("ground {}\ndaylight { hour = 23.5, speed = 60 }", "f.lua", j.world);
        j.world.state.step = 60 * 60 * 60;  // an hour of play: 60 minutes of the day per minute
        check(std::fabs(hour_now(j.world) - 11.5) < 0.01, "60 h depois: " + num(hour_now(j.world)));
    });
    test("quanta luz: dia 1; noite aberta pouco; embaixo do poste muito; atras da parede ou lampada quebrada, escuro", [] {
        auto day = yard("", 12), j = yard("archetype { name = 'x', visual = 'n.glb' }\n");
        check(light_at(day->world, {3, 1, 3}, nullptr) == 1, "dia");
        const double open = light_at(j->world, {3, 1, 3}, nullptr);
        check(open > 0.1 && open < 0.5, "noite aberta " + num(open));
        j = yard("box { name = 'wall', x = 3, y = 1, z = 0, size = 2, fixed = true }\n"
                 "box { name = 'lamp', x = 0, y = 0.2, z = -1, size = 0.2, fixed = true, archetype = 'post' }\n");
        check(lamps_on(j->world).size() == 1 && std::fabs(lamps_on(j->world)[0].at.y - 4) < 0.01 && std::fabs(lamps_on(j->world)[0].at.z) < 0.01, "lugar da lampada");
        check(light_at(j->world, {0, 1, 0.5}, nullptr) > 0.9, "embaixo do poste " + num(light_at(j->world, {0, 1, 0.5}, nullptr)));
        const double behind = light_at(j->world, {4.5, 0.4, 0}, nullptr), beside = light_at(j->world, {0, 0.4, 4.5}, nullptr);
        check(behind < beside - 0.1, "atras da parede " + num(behind) + ", aberto a mesma distancia " + num(beside));
        find_object(j->world, "lamp")->values["broken"] = Value{false, 1};
        check(lamps_on(j->world).empty() && light_at(j->world, {0, 1, 0.5}, nullptr) < 0.5, "quebrada e acesa");
        auto dark = yard("box { name = 'lamp', x = 0, y = 0.2, z = -1, size = 0.2, fixed = true, archetype = 'post' }\n");
        dark->world.lamps[0].off = "broken dark";
        find_object(dark->world, "lamp")->values["dark"] = Value{false, 1};
        check(lamps_on(dark->world).empty(), "sem energia e acesa");
        find_object(dark->world, "lamp")->values["dark"] = Value{false, 0};
        check(lamps_on(dark->world).size() == 1, "energia de volta e apagada");
    });
    test("farol numa peca: ilumina quem o feixe alcanca, de noite; nao atras da parede, nem fora dele, nem de dia muda algo", [] {
        const std::string level = "box { name = 'mast', x = 0, y = 0.2, z = 0, size = 0.2, fixed = true, archetype = 'tower' }\n"
                                  "beacon { archetype = 'tower', y = 10, range = 60, intensity = 3, aperture = 0.18, spin = 0, tilt = -0.5 }\n";  // toward +x: lands 18 m away
        auto j = yard(level + "box { name = 'wall', x = 16, y = 2, z = 3, size = 1, fixed = true }\n");
        const double in = light_at(j->world, {18, 1, 0}, nullptr), out = light_at(j->world, {-18, 1, 0}, nullptr);
        check(in > 0.9 && out < 0.5, "no feixe " + num(in) + ", fora " + num(out));
        auto hid = yard(level + "box { name = 'wall', x = 16, y = 2, z = 0, size = 2, fixed = true }\n");
        check(light_at(hid->world, {18.5, 1, 0}, nullptr) < 0.5, "atras da parede");
        check(lamps_on(yard(level, 12)->world).empty(), "de dia");
    });
    test("luz da lampada na tela: clareia o chao, a parede faz sombra", [] {
        auto shot = [&](bool wall, bool lamp, bool shell = false) {
            Lighting l;
            l.ambient_light = 0.1f, l.sun = 0;
            if (lamp) {
                Lighting::Lamp q{{0, 4, 0}, {0, -1, 0}, {1, 1, 1}};
                q.range = 10, q.angle = 1.05f, l.lamps = {q};
            }
            Video& v = shared_test_video();
            static const int cube_mesh = v.upload(cube());
            const float none[4] = {0, 0, 0, 1}, at[3] = {0, 0, 0}, over[3] = {1, 2, 0};
            DrawItem floor, block;
            Mat4 flat;
            flat.m[0] = flat.m[10] = 6, flat.m[5] = 0.1f;
            floor.mesh = block.mesh = cube_mesh, floor.model = Mat4::object(at, none, 1) * flat, block.model = Mat4::object(over, none, 0.5f);
            std::vector<DrawItem> s{floor};
            if (wall) s.push_back(block);
            const float around[3] = {0, 4, 0};
            block.model = Mat4::object(around, none, 0.1f);  // the lamp's own glass, nearer than skip
            if (shell) s.push_back(block);
            View view;
            view.target[0] = 2, view.target[1] = 0.1f, view.target[2] = 0, view.distance = 1, view.tilt = 0.9f, view.yaw = 1.57f;
            const Image img = v.photo(32, 32, view, s, l);
            return int(img.rgba[(16 * 32 + 16) * 4]);
        };
        const int dark = shot(false, false), lit = shot(false, true), shaded = shot(true, true);
        check(lit > dark + 25, "nao clareou: " + num(dark) + " -> " + num(lit));
        check(std::abs(shot(false, true, true) - lit) < 4, "o vidro da propria lampada tapou a luz");
        check(shaded < dark + 8, "atravessou a parede: " + num(shaded) + " (escuro " + num(dark) + ")");
    });
}
