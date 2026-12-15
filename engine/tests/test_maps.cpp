// Maps: one game, several places (maps/<name>/ with its own map.lua, placed.lua, patrols...).
#include "scene.h"
#include "editing.h"
#include "support.h"
#include <filesystem>
#include <fstream>

void tests_maps() {
    test("mapas: as mesmas regras em dois lugares; map.lua do mapa vem antes do geral; mapa errado avisa", [] {
        const std::string folder = (std::filesystem::temp_directory_path() / "claie_maps_test").string();
        std::filesystem::remove_all(folder);
        for (const char* m : {"/maps/a", "/maps/b/patrols"}) std::filesystem::create_directories(folder + m);
        std::ofstream(folder + "/behaviors.lua") << "behavior(\"walker\", function(self) end)\n";
        std::ofstream(folder + "/map.lua") << "return { width = 3 }\n";
        std::ofstream(folder + "/level.lua") << "ground{}\narchetype { name = \"block\", color = { 0.1, 0.2, 0.3 } }\npatrols { archetype = \"block\", behavior = \"walker\" }\n"
                                                "box { name = \"floor\", x = 0, y = 5, z = 0, size = use(\"map\").width, fixed = true }\n";
        std::ofstream(folder + "/maps/a/placed.lua") << "place { name = \"only_a\", archetype = \"block\", x = 9, z = 9 }\n";
        std::ofstream(folder + "/maps/b/map.lua") << "return { width = 1 }\n";
        std::ofstream(folder + "/maps/b/patrols/r1.patrol") << "point 0 12\n";
        std::string error;
        auto a = new_match(folder, error, "a");
        check(a != nullptr, error);
        auto b = new_match(folder, error, "b");
        check(b != nullptr, error);
        check(find_object(a->world, "only_a") && !find_object(a->world, "r1"), "a: a peca dele e nenhum soldado");
        check(!find_object(b->world, "only_a") && find_object(b->world, "r1"), "b: o soldado dele e nenhuma peca");
        check(find_object(a->world, "only_a")->color[1] == 0.2f, "cor do bloco");
        check(find_object(a->world, "floor")->half_height == 3 && find_object(b->world, "floor")->half_height == 1, "map.lua de cada um");
        check(used_file(b->world, "map") == folder + "/maps/b/map.lua" && used_file(a->world, "map") == folder + "/map.lua", "arquivo usado");
        for (int i = 0; i < 70; i++) step_once(*b);
        check(verify(b->recording, folder, "b").rfind("replay ok", 0) == 0, "replay no mesmo mapa");
        check(verify(b->recording, folder, "a").find("a fase mudou") != std::string::npos, "replay no outro mapa");
        check(new_match(folder, error, "c") == nullptr && error.find("o mapa 'c' nao existe") != std::string::npos, error);
    });
}
