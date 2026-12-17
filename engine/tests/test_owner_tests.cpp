// The owner's recorded tests (recorded_test.h): his match, the facts that settled, played again.
#include "recorded_test.h"
#include "support.h"
#include <filesystem>
#include <fstream>

namespace {

std::string folder_with(const char* name, const char* level) {
    const std::string p = std::string(CLAI_FAILED_PHOTOS) + "/" + name;
    std::filesystem::remove_all(p + "/recorded_tests");
    std::filesystem::create_directories(p);
    std::ofstream(p + "/behaviors.lua") << "behavior('b', function(eu)\n"
                                           "  if game.command(1) == 'press' then game.set(eu, 'pressed', game.value(eu, 'pressed', 0) + 1) end\n"
                                           "  game.set(eu, 'tick', game.value(eu, 'tick', 0) + 1)\n"
                                           "end)";
    std::ofstream(p + "/level.lua") << level;
    return p;
}

const char* LEVEL = "ground {} sphere { name = 'a', y = 0.5, behavior = 'b' }";

}  // namespace

void tests_owner_tests() {
    test("teste gravado: guarda o que mudou e parou, repete e confere; mudou, diz o que", [] {
        const std::string f = folder_with("gravado", LEVEL);
        Game j;
        load(j, f);
        for (int i = 0; i < 300; i++) {
            if (i == 30 || i == 90) j.queue.push_back({0, 1, "press"});
            step_once(j);
        }
        const std::string path = f + "/recorded_tests/aperta.txt";
        const std::string said = record_test(j, "aperta", "apertar duas vezes conta 2", path);
        check(said.find("1 fatos") != std::string::npos && said.find("a pressed = 2") != std::string::npos, said);  // tick never settles
        const std::string text = read_text_file(path);
        check(recorded_test_says(text) == "apertar duas vezes conta 2", recorded_test_says(text));
        check(recorded_tests(f).size() == 1, "lista");
        check(run_recorded_test(text, f).empty(), run_recorded_test(text, f));
        std::ofstream(f + "/behaviors.lua") << "behavior('b', function(eu) end)";  // the game changed: it says what
        const std::string r = run_recorded_test(text, f);
        check(r.find("a pressed era 2") != std::string::npos, r);
        check(record_test(j, "com espaco", "", path).rfind("erro", 0) == 0, "nome ruim");
    });
}
