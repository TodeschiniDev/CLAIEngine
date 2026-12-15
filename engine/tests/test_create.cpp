// Testes de criar e destruir objetos durante a partida (inclusive voltando no tempo).
#include "support.h"
#include <algorithm>
#include <cmath>

namespace {

// Uma "fabrica" solta esferas de tempos em tempos; cada esfera some sozinha depois de pousar.
const char* FACTORY = R"(
behavior("fabrica", function(eu)
  local p = game.step()
  if p % 40 == 10 then
    game.create("sphere", { x = (p % 7) - 3, y = 6, z = (p % 5) - 2, radius = 0.3, behavior = "efemera" })
  end
end)
behavior("efemera", function(eu)
  if game.on_ground(eu) and game.random() < 0.05 then game.destroy(eu) end
end)
seed(5)
ground {}
box { name = "fabrica", y = 0.5, fixed = true, behavior = "fabrica" }
box { name = "pedra", x = 1, y = 0.5, z = 1 }
)";

void prepare(Game& j) {
    j.scripts.run_text(FACTORY, "fabrica.lua", j.world);
    j.world.loading = false;
}

void advance(Game& j, int n) {
    for (int i = 0; i < n; i++) step_once(j);
}

uint64_t without_rewind(int steps) {
    Game j;
    prepare(j);
    advance(j, steps);
    return fingerprint(j.world);
}

}  // namespace

// Usada no --fingerprint: Windows e Linux precisam dar o mesmo numero.
uint64_t fingerprint_create() { return without_rewind(600); }

void tests_create() {
    test("objetos nascem e somem durante a partida", [] {
        Game j;
        prepare(j);
        size_t initial = j.world.state.objects.size(), largest = initial;
        for (int i = 0; i < 600; i++) {
            step_once(j);
            largest = std::max(largest, j.world.state.objects.size());
        }
        check(j.world.state.created == 15, "criados: " + std::to_string(j.world.state.created));
        check(largest > initial && j.world.state.objects.size() < initial + 15, "nao nasceu ou nao sumiu nenhum");
        check(!j.world.state.free_bodies.empty() || j.world.state.next_body < 20, "numeros de corpo nao reaproveitados");
    });
    test("voltar antes de criar: objetos criados depois somem e nascem de novo iguais", [] {
        Game j;
        prepare(j);
        advance(j, 100);
        Snapshot f = snapshot(j.world);
        advance(j, 250);
        restore(j.world, f);
        check(j.world.state.step == 100, "passo errado");
        advance(j, 500);
        check(fingerprint(j.world) == without_rewind(600), "partida com volta no tempo deu outro resultado");
    });
    test("voltar depois de destruir: objetos destruidos voltam", [] {
        Game j;
        prepare(j);
        advance(j, 300);
        Snapshot f = snapshot(j.world);
        size_t before = j.world.state.objects.size();
        advance(j, 200);
        restore(j.world, f);
        check(j.world.state.objects.size() == before, "numero de objetos nao voltou");
        advance(j, 300);
        check(fingerprint(j.world) == without_rewind(600), "partida com volta no tempo deu outro resultado");
    });
    test("restaurar a mesma foto duas vezes da a mesma fisica", [] {
        Game a, b;
        prepare(a);
        advance(a, 250);
        Snapshot f = snapshot(a.world);
        prepare(b);
        advance(b, 40);
        restore(a.world, f);
        restore(b.world, f);
        advance(a, 200);
        advance(b, 200);
        check(fingerprint(a.world) == fingerprint(b.world), "historias diferentes, mesma foto, resultados diferentes");
    });
    test("criar e destruir com erro explica", [] {
        Game j;
        prepare(j);
        std::string e = error_of([&] { j.scripts.run_text("game.create('piramide', {})", "t.lua", j.world); });
        check(contains(e, "aceita \"box\" ou \"sphere\""), e);
        e = error_of([&] { j.scripts.run_text("box { name = 'x' }", "t.lua", j.world); });
        check(contains(e, "durante a partida, crie com game.create(\"box\""), e);
        e = error_of([&] { j.scripts.run_text("game.create('box', { name = 'pedra' })", "t.lua", j.world); });
        check(contains(e, "ja existe um objeto chamado 'pedra'"), e);
    });
}

void tests_place() {
    test("posicionar leva o objeto parado e vale na volta no tempo", [] {
        Game j;
        prepare(j);
        j.scripts.run_text("game.place(game.find('pedra'), 2, 3, -1)", "t.lua", j.world);
        Vector3 p = j.world.physics.position(find_object(j.world, "pedra")->body);
        check(std::abs(p.x - 2) < 1e-5 && std::abs(p.y - 3) < 1e-5 && std::abs(p.z + 1) < 1e-5, "posicao errada");
        Snapshot f = snapshot(j.world);
        advance(j, 100);
        uint64_t a = fingerprint(j.world);
        restore(j.world, f);
        advance(j, 100);
        check(fingerprint(j.world) == a, "volta no tempo deu outro resultado");
    });
    test("pedra pequena e rapida nao atravessa o chao", [] {
        Game j;
        j.scripts.run_text("box { name = 'floor', y = -0.05, size = 0.05, fixed = true }\n"
                           "sphere { name = 's', y = 1, radius = 0.05 }", "f.lua", j.world);
        j.world.loading = false;
        Object& o = *find_object(j.world, "s");
        j.world.physics.impulse(o.body, {0, -40, 0});
        advance(j, 30);
        check(j.world.physics.position(o.body).y > -0.1, "atravessou: y " + num(j.world.physics.position(o.body).y));
    });
}
