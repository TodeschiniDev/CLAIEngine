// Testes de caminhos (navigation{} e game.heading): contornar um muro, repetir igual, voltar no tempo.
#include "support.h"
#include <cmath>

namespace {

// Um muro de caixas paradas entre o andarilho e o destino: ele precisa dar a volta.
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

// Usada no --fingerprint: o mapa e a caminhada precisam dar o mesmo numero em Windows e Linux.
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
        step_once(j);  // passo 0: o feixe aponta para +x, descendo: pega o alvo a 7 m
        check(find_object(j.world, "alvo")->values["light"].number == 1, "feixe apontado para o alvo nao acertou");
        check(find_object(j.world, "longe")->values["light"].number == 0, "acertou alem do alcance");
        advance(j, 180);  // 3 s a 1 rad/s: o feixe virou para o outro lado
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
}
