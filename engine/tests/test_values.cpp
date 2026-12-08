// Testes de valores guardados nos objetos (game.value / game.set / valores = {...}).
#include "support.h"

namespace {

// O tanque gasta 1 de oleo por passo e anota quando secar.
const char* TANK = R"(
behavior("tanque", function(eu)
  local oleo = game.value(eu, "oleo")
  if oleo > 0 then game.set(eu, "oleo", oleo - 1) end
  if oleo == 1 then game.set(eu, "estado", "seco") end
  if game.value(eu, "nao_existe", 7) ~= 7 then error("padrao errado") end
end)
ground {}
box { name = "tanque", y = 0.5, fixed = true, behavior = "tanque", values = { oleo = 3, cor_nome = "azul" } }
)";

void prepare(Game& j, const char* level = TANK) {
    j.scripts.run_text(level, "tanque.lua", j.world);
    j.world.loading = false;
}

}  // namespace

void tests_values() {
    test("valores nascem com o objeto e mudam no passo", [] {
        Game j;
        prepare(j);
        check(contains(respond(j, "where tanque"), "oleo=3"), respond(j, "where tanque"));
        for (int i = 0; i < 5; i++) step_once(j);
        std::string r = respond(j, "where tanque");
        check(contains(r, "oleo=0") && contains(r, "estado=seco") && contains(r, "cor_nome=azul"), r);
    });
    test("valores entram na foto e na impressao", [] {
        Game j;
        prepare(j);
        Snapshot f = snapshot(j.world);
        uint64_t before = fingerprint(j.world);
        step_once(j);
        Object* t = find_object(j.world, "tanque");
        check(t->values["oleo"].number == 2, "oleo nao baixou");
        restore(j.world, f);
        check(find_object(j.world, "tanque")->values["oleo"].number == 3, "restaurar nao voltou o valor");
        check(fingerprint(j.world) == before, "impressao mudou ao restaurar");
        find_object(j.world, "tanque")->values["oleo"].number = 4;
        check(fingerprint(j.world) != before, "impressao nao ve o valor");
    });
    test("definir nil apaga; valor invalido da erro claro", [] {
        Game j;
        prepare(j, "behavior('x', function(eu) game.set(eu, 'a', nil) game.set(eu, 'b', {}) end) "
                    "ground {} box { name = 'x', y = 0.5, behavior = 'x', values = { a = 1 } }");
        std::string e = error_of([&] { step_once(j); });
        check(contains(e, "valor 'b' precisa ser numero ou texto"), e);
        check(find_object(j.world, "x")->values.count("a") == 0, "nil nao apagou");
    });
}
