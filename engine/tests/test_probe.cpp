// Feeling the world: game.ray tells what is ahead (name, archetype); game.solid(false) lets a character through.
#include "commands.h"
#include "rewind.h"
#include "scene.h"
#include "support.h"
#include <cmath>
#include <filesystem>
#include <fstream>

namespace {

const char* LEVEL = R"(
ground {}
archetype { name = "barrier" }
archetype { name = "rubble" }
test_switch { name = "FREEZE", text = "Congelar", key = "F5" }
test_switch { name = "SHOW", text = "Ver", view = true }
gizmo { switch = "SHOW", shape = "circle", behavior = "walker", range = "hear" }
character { name = "player", behavior = "walker", x = 0, y = 0.9, z = 0, height = 1.8, radius = 0.3 }
box { name = "wall", archetype = "barrier", x = 0, y = 1, z = 3, size = 1, fixed = true }
)";
// Looks ahead at knee height; with "ghost" set, goes through everything, carried 0.1 m along +z each step.
const char* BEHAVIORS = R"(
behavior("walker", function(self)
  local x, y, z = game.position(self)
  local f, name, kind = game.ray(self, x, 0.5, z, x, 0.5, z + 5)
  game.set(self, "ahead", f and f * 5 or -1)
  game.set(self, "what", kind or "")
  game.set(self, "frozen", game.switch("FREEZE") and 1 or 0)
  game.set(self, "hear", 3)
  if game.value(self, "swap", 0) == 1 then
    game.set(self, "swapped", game.swap(game.find("wall"), "rubble") and 1 or 0)
    game.set(self, "missing", game.swap(game.find("wall"), "nothing") and 1 or 0)
    game.set(self, "swap", 0)
  end
  if game.value(self, "ghost", 0) == 1 then
    game.solid(self, false)
    game.place(self, x, 0.9, z + 0.1)
  else
    game.solid(self, true)
    game.impulse(self, 0, 0, 3 - select(3, game.velocity(self)))
  end
end)
)";

std::unique_ptr<Game> probe_match(bool ghost) {
    const std::string folder = (std::filesystem::temp_directory_path() / "claie_probe_test").string();
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    std::ofstream(folder + "/behaviors.lua") << BEHAVIORS;
    std::ofstream(folder + "/level.lua") << LEVEL;
    std::string error;
    auto j = new_match(folder, error);
    check(j != nullptr, error);
    find_object(j->world, "player")->values["ghost"] = Value{false, ghost ? 1.0 : 0.0, ""};
    return j;
}

}  // namespace

void tests_probe() {
    test("game.ray: ve a parede a frente com o arquetipo; fantasma atravessa, solido para nela", [] {
        auto j = probe_match(false);
        step_once(*j);
        const Object* p = find_object(j->world, "player");
        check(std::abs(p->values.at("ahead").number - 2) < 0.05, "parede a 2 m: " + std::to_string(p->values.at("ahead").number));
        check(p->values.at("what").str == "barrier", "arquetipo: " + p->values.at("what").str);
        for (int i = 0; i < 120; i++) step_once(*j);
        check(j->world.physics.position(p->body).z < 2.0, "solido: parou na parede");
        auto g = probe_match(true);
        for (int i = 0; i < 60; i++) step_once(*g);
        const Object* q = find_object(g->world, "player");
        check(j->world.physics.position(p->body).z < 2.0 && g->world.physics.position(q->body).z > 5.5, "fantasma: passou");
        find_object(j->world, "player")->values["swap"] = Value{false, 1, ""};
        step_once(*j);
        const Snapshot after = snapshot(j->world);
        restore(j->world, after);  // the swapped piece comes back swapped
        p = find_object(j->world, "player");
        check(find_object(j->world, "wall")->archetype == "rubble" && p->values.at("swapped").number == 1, "game.swap trocou");
        check(p->values.at("missing").number == 0 && find_object(j->world, "wall")->archetype == "rubble", "sem o modelo: fica");
    });
    test("chaves de teste: a da partida passa pela fila (replay repete); a de desenho vale na hora e mostra o circulo", [] {
        auto j = probe_match(false);
        step_once(*j);
        const View seen;
        const size_t plain = build_overlay(j->world, 640, 400, &seen).veil.size();
        check(toggle_switch(*j, "FREEZE") == "Congelar: ligado", "mensagem");
        check(find_object(j->world, "player")->values.at("frozen").number == 0, "antes do passo");
        step_once(*j);
        check(find_object(j->world, "player")->values.at("frozen").number == 1, "depois do passo");
        check(toggle_switch(*j, "SHOW") == "Ver: ligado" && switch_is_on(j->world, "SHOW"), "desenho na hora");
        check(build_overlay(j->world, 640, 400, &seen).veil.size() > plain + 60, "circulo transparente");
        check(toggle_switch(*j, "NADA").rfind("erro", 0) == 0, "chave que nao existe");
    });
    test("voltar no tempo: mostra o passo pedido; refazer com os mesmos comandos chega ao mesmo mundo", [] {
        auto j = probe_match(false);
        Rewind r;
        r.keep = 100;
        for (int i = 0; i < 150; i++) {
            if (i % 20 == 0) j->queue.push_back({0, 1, i % 40 ? "jump" : "attack"});
            step_once(*j);
            remember(r, *j);
        }
        check(r.past.size() == 100 && r.last() == j->world.state.step, "guardou os ultimos 100");
        const uint64_t end = fingerprint(j->world), last = r.last();
        go_to(r, *j, last - 60);
        check(j->world.state.step == last - 60 && r.back, "voltou 60 passos");
        go_to(r, *j, last - 61);
        check(j->world.state.step == last - 61, "voltou mais um");
        play_again(r, *j);
        check(j->world.state.step == last && fingerprint(j->world) == end, "refeito igual");
        check(r.past.size() == 100, "o passado segue inteiro");
        go_to(r, *j, last - 10);
        leave(r, *j);
        check(!r.back && r.last() == last - 10 && j->recording.finish == last - 10, "seguir dali corta o resto");
        step_once(*j), step_once(*j), remember(r, *j);  // a step nobody kept: starts over, never a gap
        check(r.past.size() == 1 && go_to(r, *j, r.first() + 50).rfind("passo", 0) == 0, "sem buracos no passado");
        go_to(r, *j, r.last()), leave(r, *j);
        j->stepped = [&](const Game& g) { remember(r, g); };
        respond(*j, "step 30");
        check(r.past.size() == 31, "o comando step tambem guarda");
    });
    test("voltar no tempo: o trecho de uma pose e refazer volta ao mesmo quadro", [] {
        auto j = probe_match(false);
        Rewind r;
        for (int i = 0; i < 100; i++) {
            Value& v = j->world.state.objects[0].values["pose"];
            v.text = true, v.str = i >= 40 && i < 70 ? "pulo" : "";
            step_once(*j);
            remember(r, *j);
        }
        uint64_t from = 0, to = 0;
        check(!pose_span(r, r.first() + 20, from, to), "sem pose ali");
        go_to(r, *j, r.first() + 55);
        check(pose_span(r, j->world.state.step, from, to) && to - from == 31, "o trecho da pose");
        const uint64_t shown = j->world.state.step;
        redo_from(r, *j, from);
        check(j->world.state.step == shown && r.back, "volta ao quadro mostrado");
    });
}
