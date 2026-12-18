// Path tests (navigation{}, game.heading): around a wall, repeatable, rewind.
#include "terrain.h"
#include "scene.h"
#include "editor.h"
#include "support.h"
#include <cmath>

namespace {

// A wall of static boxes between walker and goal: it must go around.
const char* WALL = R"(
behavior("andarilho", function(eu)
  local dx, dz, falta = game.heading(eu, 3, 0.5, 0)
  local vx, _, vz = game.velocity(eu)
  if dx == nil or falta < 0.2 then game.impulse(eu, -vx, 0, -vz) return end
  game.impulse(eu, dx * 2 - vx, 0, dz * 2 - vz)
end)
seed(3)
ground {}
navigation { radius = 0.35, size = 8 }
for z = -2, 2 do box { name = "muro_" .. z, x = 0, y = 0.5, z = z, fixed = true } end
sphere { name = "andarilho", x = -3, y = 0.3, z = 0.2, radius = 0.3, behavior = "andarilho" }
)";

void prepare(Game& j, const char* level = WALL) {
    j.scripts.run_text(level, "muro.lua", j.world);
    j.world.loading = false;
    build_navigation(j.world);
}

void advance(Game& j, int n) {
    for (int i = 0; i < n; i++) step_once(j);
}

Vector3 where(Game& j, const char* name) { return j.world.physics.position(find_object(j.world, name)->body); }

}  // namespace

// Used by --fingerprint: mesh and walk must give the same number on Windows and Linux.
uint64_t fingerprint_navigation() {
    Game j;
    prepare(j);
    advance(j, 600);
    return fingerprint(j.world) ^ j.world.navigation.fingerprint();
}

void tests_navigation() {
    test("mapa de caminhos feito ao carregar", [] {
        Game j;
        prepare(j);
        check(j.world.navigation.ready() && j.world.navigation.polygons() > 0, "mapa nao foi feito");
        check(contains(j.world.events.recent(5), "mapa de caminhos"), j.world.events.recent(5));
    });
    test("fit: o mapa de caminhos cresce ate as patrulhas e pecas longe do quadrado pedido", [] {
        for (const bool fit : {false, true}) {
            Game j;
            std::string level = WALL;
            if (fit) level.replace(level.find("size = 8 }"), 10, "size = 8, fit = 4 }");
            j.scripts.run_text(level, "muro.lua", j.world);
            j.world.patrols.push_back(Patrol{"longe", {{30, 2, 0}, {34, -3, 0}}});
            j.world.loading = false;
            build_navigation(j.world);
            check(j.world.navigation.path({-3, 0.5, 0.2}, {34, 0.5, -3}).empty() != fit, fit ? "nao cresceu" : "cresceu sem pedir");
        }
    });
    test("mapa grande em pedacos: caminho atravessa os pedacos; refazer so refaz o pedaco mexido, igual a fazer do zero", [] {
        const std::string big = "seed(3)\nbox { name = \"chao\", x = 0, y = -150, z = 0, size = 150, fixed = true }\nnavigation { radius = 0.35, size = 150, cell = 0.3 }\n"
                                "for z = -6, 6 do box { name = \"muro_\" .. z, x = 0.5, y = 0.5, z = z, fixed = true } end\n";
        const std::string more = "box { name = \"novo\", x = 100, y = 0.5, z = 100, fixed = true }\n";
        Game j;
        j.scripts.run_text(big, "grande.lua", j.world);
        j.world.loading = false;
        build_navigation(j.world);
        check(j.world.navigation.rebuilt() == 9, "3 x 3 pedacos: " + std::to_string(j.world.navigation.rebuilt()));
        const auto p = j.world.navigation.path({-140, 0.1, 0}, {140, 0.1, 0});
        check(!p.empty() && std::fabs(p.back().x - 140) < 0.5, "caminho de ponta a ponta: " + std::to_string(p.size()) + (p.empty() ? "" : " fim " + std::to_string(p.back().x) + " " + std::to_string(p.back().z)) + " poligonos " + std::to_string(j.world.navigation.polygons()));
        bool around = false;
        for (const Vector3& q : p) around |= std::fabs(q.z) > 6;
        check(around, "da a volta no muro");
        build_navigation(j.world);
        check(j.world.navigation.rebuilt() == 0, "nada mudou: nada refeito");
        j.world.loading = true;  // a piece placed (the editor does the same)
        j.scripts.run_text(more, "mais.lua", j.world);
        j.world.loading = false;
        build_navigation(j.world);
        check(j.world.navigation.rebuilt() == 1, "so o pedaco da caixa: " + std::to_string(j.world.navigation.rebuilt()));
        Game k;
        k.scripts.run_text(big + more, "grande.lua", k.world);
        k.world.loading = false;
        build_navigation(k.world);
        check(k.world.navigation.fingerprint() == j.world.navigation.fingerprint(), "refeito em parte = feito do zero");
    });
    test("path contorna o muro", [] {
        Game j;
        prepare(j);
        std::string r = respond(j, "path andarilho 3 0.5 0");
        auto pts = j.world.navigation.path(where(j, "andarilho"), {3, 0.5, 0});
        check(pts.size() >= 3, "path reto atravessaria o muro: " + r);
        for (const Vector3& p : pts)
            check(std::fabs(p.x) > 0.5 + 0.3 || std::fabs(p.z) > 2.5 + 0.3, "ponto dentro ou rente ao muro: " + r);
    });
    test("andarilho chega ao destino dando a volta", [] {
        Game j;
        prepare(j);
        double max_z = 0;
        for (int i = 0; i < 900; i++) step_once(j), max_z = std::fmax(max_z, std::fabs(where(j, "andarilho").z));
        Vector3 p = where(j, "andarilho");
        check(std::fabs(p.x - 3) < 0.4 && std::fabs(p.z) < 0.4, "parou em x=" + num(p.x) + " z=" + num(p.z));
        check(max_z > 2.5, "nao deu a volta no muro (maior |z| " + num(max_z) + ")");
    });
    test("caminhada repete igual, inclusive voltando no tempo", [] {
        Game a, b;
        prepare(a), prepare(b);
        check(a.world.navigation.fingerprint() == b.world.navigation.fingerprint(), "mapa saiu diferente");
        advance(a, 300);
        advance(b, 120);
        Snapshot f = snapshot(b.world);
        advance(b, 100);
        restore(b.world, f);
        advance(b, 180);
        check(fingerprint(a.world) == fingerprint(b.world), "voltar no tempo mudou a caminhada");
    });
    test("game.nearby lista quem esta perto, na ordem dos objetos", [] {
        Game j;
        prepare(j, "behavior('olho', function(eu) local t = {} "
                    "for _, o in ipairs(game.nearby(eu, 2)) do t[#t + 1] = game.name(o) end "
                    "game.log('perto: ' .. table.concat(t, ' ')) end) "
                    "ground {} box { name = 'longe', x = 5, y = 0.5, fixed = true } "
                    "box { name = 'b', x = 1, y = 0.5, fixed = true } "
                    "sphere { name = 'olho', y = 0.5, behavior = 'olho', fixed = true } "
                    "box { name = 'a', x = -1.5, y = 0.5, fixed = true }");
        step_once(j);
        check(contains(j.world.events.recent(1), "perto: b a"), j.world.events.recent(1));
    });
    test("game.in_beam: o feixe do farol passa pelo objeto e depois sai", [] {
        Game j;
        prepare(j, "behavior('alvo', function(eu) game.set(eu, 'light', game.in_beam(eu) and 1 or 0) end) "
                    "ground {} beacon { y = 5, range = 30, spin = 1, aperture = 0.3, tilt = -0.6 } "
                    "sphere { name = 'alvo', x = 7, y = 0.5, z = 0, fixed = true, behavior = 'alvo' } "
                    "sphere { name = 'longe', x = 60, y = 0.5, z = 0, fixed = true, behavior = 'alvo' }");
        step_once(j);  // step 0: beam points +x, downward: hits the target at 7 m
        check(find_object(j.world, "alvo")->values["light"].number == 1, "feixe apontado para o alvo nao acertou");
        check(find_object(j.world, "longe")->values["light"].number == 0, "acertou alem do alcance");
        advance(j, 180);  // 3 s at 1 rad/s: the beam turned the other way
        check(find_object(j.world, "alvo")->values["light"].number == 0, "feixe virado para o outro lado ainda acerta");
    });
    test("game.in_beam: farol preso a objeto, uma volta inteira pega o alvo uma vez", [] {
        Game j;
        prepare(j, "behavior('alvo', function(eu) if game.in_beam(eu) then "
                    "game.set(eu, 'vezes', game.value(eu, 'vezes', 0) + 1) end end) "
                    "ground {} box { name = 'lampada', y = 5.3, fixed = true } "
                    "beacon { object = 'lampada', range = 45, spin = 0.6, aperture = 0.4, tilt = -0.5 } "
                    "sphere { name = 'alvo', x = -10, y = 0.35, z = 8.3, fixed = true, behavior = 'alvo' }");
        advance(j, 630);  // 10,5 s: uma volta a 0,6 rad/s
        double times = find_object(j.world, "alvo")->values["vezes"].number;
        check(times > 40 && times < 200, "passos no feixe em uma volta: " + num(times));
    });
    test("erros claros de navegacao", [] {
        Game j;
        std::string e = error_of([&] {
            prepare(j, "behavior('x', function(eu) game.heading(eu, 0, 0, 0) end) ground {} "
                        "sphere { name = 'a', y = 1, behavior = 'x' }");
            step_once(j);
        });
        check(contains(e, "navigation{}"), e);
        Game k;
        e = error_of([&] { prepare(k, "navigation { radius = 0.3 }"); });
        check(contains(e, "objetos parados"), e);
    });
    test("inclinacao maxima: o mesmo numero diz o que e ingreme, fecha o caminho e poe as setas com X", [] {
        Game j;
        j.scripts.run_text("tunable { name = 'TOP', value = 35, min = 10, max = 55, text = '' } tunable { name = 'FAR', value = 9, min = 0, max = 25, text = '' }"
                           " behavior('p', function(self) end)", "behaviors.lua", j.world);
        j.scripts.run_text("terrain { seed = 5, size = 512, chunk = 64, height = 0, load_radius = 120 } steep { max = 'TOP', marks = 'FAR', behavior = 'p' }"
                           " navigation { x = 0, z = 0, size = 30 } character { name = 'p', x = 0, y = 4, z = -14, behavior = 'p' }", "level.lua", j.world);
        j.world.loading = false;
        update_terrain(j.world, true);
        Editor e;
        e.toggle(j.world);
        for (double x = -28; x <= 28; x += 4) e.run("sculpt raise " + num(x) + " 0 8 2.5", j.world);  // a long ridge across
        double ux, uz, most = 0;
        for (double z = -8; z < 0; z += 0.5) most = std::max(most, std::atan((terrain_height(j.world.terrain, 0, z + 0.5) - terrain_height(j.world.terrain, 0, z - 0.5))) * 57.3);
        check(most > 40 && most < 49, "subida do teste: " + num(most));
        check(too_steep(j.world, 0, -4, ux, uz) && uz > 0.9 && !too_steep(j.world, 0, -14, ux, uz), "ingreme");
        auto length = [&] {
            build_navigation(j.world);
            const auto path = j.world.navigation.path({0, terrain_height(j.world.terrain, 0, -14), -14}, {0, terrain_height(j.world.terrain, 0, 14), 14});
            return path.empty() ? 0.0 : path.back().z;
        };
        check(length() < 5, "o caminho passou por cima");
        std::vector<VeilVertex> marks;
        const float eye[3] = {0, 10, -20};
        j.world.physics.place(find_object(j.world, "p")->body, {0, 3, -7});
        add_gizmos(j.world, eye, marks);
        bool on_slope = !marks.empty();
        for (const VeilVertex& v : marks) on_slope = on_slope && std::hypot(v.pos[0], v.pos[2] + 7) < 9.5f;
        check(on_slope, "setas: " + std::to_string(marks.size()));
        check(e.run("tune TOP 55", j.world).ok && e.paths_stale, "mudar o numero refaz os caminhos");
        check(length() > 13, "com 55 graus, passa: " + num(length()));
        marks.clear(), add_gizmos(j.world, eye, marks);
        check(marks.empty(), "sem setas");
    });
}
