// Soldiers' patrols: the route files, one soldier per route, and what a soldier sees (cone, range, walls).
#include "editor.h"
#include "scene.h"
#include "support.h"
#include <filesystem>
#include <fstream>

namespace {

const char* LEVEL = R"(
ground {}
character { name = "player", x = 0, y = 1, z = 10, height = 1.8, radius = 0.3 }
patrols { behavior = "soldier" }
)";
// Each step the soldier writes how much it sees of the player, looking along +z, -z and +x.
const char* BEHAVIORS = R"(
behavior("soldier", function(self)
  local p = game.find("player")
  game.set(self, "ahead", game.sight(self, p, 30, 60, 0, 1))
  game.set(self, "behind", game.sight(self, p, 30, 60, 0, -1))
  game.set(self, "short", game.sight(self, p, 5, 60, 0, 1))
  game.set(self, "points", #game.patrol(self))
end)
)";

std::unique_ptr<Game> patrol_match(const std::string& extra = "") {
    const std::string folder = (std::filesystem::temp_directory_path() / "claie_patrol_test").string();
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder + "/patrols");
    std::ofstream(folder + "/behaviors.lua") << BEHAVIORS;
    std::ofstream(folder + "/level.lua") << LEVEL << extra;
    std::ofstream(folder + "/patrols/patrol_001.patrol") << "point 0 0 wait 2\npoint 0 20\npoint 10 20\n";
    std::string error;
    auto j = new_match(folder, error);
    check(j != nullptr, error);
    for (int i = 0; i < 30; i++) step_once(*j);
    return j;
}

double value(Game& j, const char* key) { return find_object(j.world, "patrol_001")->values.at(key).number; }

}  // namespace

void tests_patrol() {
    test("patrulha: arquivo escrito e lido de volta; linha estranha vira erro claro", [] {
        Patrol p, back;
        p.points = {{1.5, -2, 3}, {4, 5, 0}};
        check(read_patrol(write_patrol(p), back).empty() && back.points == p.points, "ida e volta");
        check(!read_patrol("point 1\n", back).empty() && !read_patrol("", back).empty(), "ponto sem z / vazia");
        check(read_patrol("point 1 2 pause 3\n", back).find("wait") != std::string::npos, "so wait depois do ponto");
    });
    test("patrulha: um soldado por rota, no primeiro ponto, com a rota em game.patrol", [] {
        auto j = patrol_match();
        const Object* s = find_object(j->world, "patrol_001");
        check(s && s->behavior == "soldier" && s->shape == ShapeKind::capsule, "soldado criado");
        const Vector3 p = j->world.physics.position(s->body);
        check(std::abs(p.x) < 0.1 && std::abs(p.z) < 0.1 && p.y > 0.5 && p.y < 1.2, "no primeiro ponto, em pe");
        check(value(*j, "points") == 3, "3 pontos");
    });
    test("visao: de frente ve o jogador; de costas e longe, nao; parede no meio esconde", [] {
        auto j = patrol_match();
        check(value(*j, "ahead") == 1, "de frente " + std::to_string(value(*j, "ahead")));
        check(value(*j, "behind") == 0 && value(*j, "short") == 0, "de costas / alem do alcance");
        auto k = patrol_match("box { name = \"wall\", x = 0, y = 1.5, z = 5, size = 1.5, fixed = true }\n");
        check(value(*k, "ahead") == 0, "atras da parede " + std::to_string(value(*k, "ahead")));
        auto low = patrol_match("box { name = \"low\", x = 0, y = 0.55, z = 8.9, size = 0.55, fixed = true }\n");
        check(value(*low, "ahead") == 0.5, "mureta: so a cabeca " + std::to_string(value(*low, "ahead")));
    });
    test("patrulha: rota apagada leva o soldado; rota nova traz outro, sem recomecar", [] {
        auto j = patrol_match();
        j->world.patrols.push_back(Patrol{"patrol_002", {{5, 5, 0}}});
        j->world.patrols.erase(j->world.patrols.begin());
        sync_patrol_soldiers(j->world);
        check(!find_object(j->world, "patrol_001") && find_object(j->world, "patrol_002"), "trocou o soldado");
        check(find_object(j->world, "player") != nullptr, "jogador fica");
    });
    test("editor: patrulha nova traz o soldado; desfazer leva; o arquivo e gravado e apagado", [] {
        auto j = patrol_match();
        Editor e;
        e.toggle(j->world);
        check(e.run("patrol_new 5 5", j->world).ok && e.patrol == "patrol_002", "nova: " + e.message);
        check(e.run("patrol_add patrol_002 10 5", j->world).ok && e.run("patrol_wait patrol_002 1 4", j->world).ok, e.message);
        check(find_object(j->world, "patrol_002") && j->world.patrols.size() == 2, "soldado novo");
        check(j->world.patrols[1].points.size() == 2 && j->world.patrols[1].points[1].wait == 4, "pontos e espera");
        const std::string folder = j->world.folder;
        e.edits.save_patrols(folder);
        check(std::filesystem::exists(folder + "/patrols/patrol_002.patrol"), "arquivo gravado");
        e.run("undo", j->world), e.run("undo", j->world), e.run("undo", j->world);
        check(!find_object(j->world, "patrol_002") && j->world.patrols.size() == 1, "desfeito: soldado foi");
        e.edits.save_patrols(folder);
        check(!std::filesystem::exists(folder + "/patrols/patrol_002.patrol"), "arquivo apagado");
        check(!e.run("patrol_wait patrol_001 9 2", j->world).ok, "ponto que nao existe vira erro");
    });
}
