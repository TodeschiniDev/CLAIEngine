// The owner's recorded tests (recorded_test.h): his match, the facts that settled, played again.
#include "creation.h"
#include "recorded_test.h"
#include "support.h"
#include <cmath>
#include <filesystem>
#include <fstream>

namespace {

std::string folder_with(const char* name, const char* level) {
    const std::string p = std::string(CLAI_FAILED_PHOTOS) + "/" + name;
    std::filesystem::remove_all(p + "/recorded_tests"), std::filesystem::remove_all(p + "/recordings");
    std::filesystem::create_directories(p);
    std::ofstream(p + "/behaviors.lua") << "behavior('b', function(eu)\n"
                                           "  if game.command(1) == 'press' then game.set(eu, 'pressed', game.value(eu, 'pressed', 0) + 1) end\n"
                                           "  game.set(eu, 'tick', game.value(eu, 'tick', 0) + 1)\n"
                                           "end)";
    std::ofstream(p + "/level.lua") << level;
    return p;
}

const char* LEVEL = "ground {} sphere { name = 'a', y = 0.5, behavior = 'b' } camera { follow = 'a' }";

double pressed(Game& g) { return find_object(g.world, "a")->values["pressed"].number; }

// A match of 'steps' with presses at those steps, the player first put at x z.
void play(Game& g, const std::string& f, int steps, std::initializer_list<int> presses, float x = 0, float z = 0) {
    load(g, f);
    const Object& a = *find_object(g.world, "a");
    if (x != 0 || z != 0) g.world.physics.place(a.body, {x, a.half_height + 0.1, z});  // as the editor puts the player
    for (int i = 0; i < steps; i++) {
        for (int p : presses)
            if (i == p) g.queue.push_back({0, 1, "press"});
        step_once(g);
    }
}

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
    test("teste gravado: termina no quadro mostrado, comeca onde o editor pos o jogador; problema e seguir", [] {
        const std::string f = folder_with("gravado2", LEVEL);
        Game whole, cut;
        play(whole, f, 300, {90, 200}, 3, 2);
        play(cut, f, 150, {90}, 3, 2);
        cut.recording = whole.recording;  // as the Linha do tempo back at step 150: the later press is not in it
        const float start[3] = {3, 0, 2};
        const std::string said = record_test(cut, "corte", "uma vez", f + "/recorded_tests/corte.txt", start);
        check(said.find("a pressed = 1") != std::string::npos, said);
        const std::string text = read_text_file(f + "/recorded_tests/corte.txt");
        check(run_recorded_test(text, f).empty(), run_recorded_test(text, f));
        check(record_test(cut, "corte", "", f + "/x.txt").rfind("erro", 0) == 0, "sem o lugar de inicio a repeticao sai outra");
        const std::string p = record_test_command(whole, "record o botao nao faz nada", f, start);
        check(p.rfind("gravado", 0) == 0 && recorded_tests(f).size() == 1, p);  // not a test
        const auto made = *std::filesystem::directory_iterator(f + "/recordings");
        check(recorded_test_says(read_text_file(made.path().string())) == "o botao nao faz nada", made.path().string());
        Game again;
        load(again, f);
        const std::string followed = record_test_command(again, "follow " + made.path().stem().string(), f, nullptr);
        for (int i = 0; i < 300; i++) step_once(again);
        check(followed.rfind("seguindo", 0) == 0 && pressed(again) == 2 && !again.follow, followed + " " + num(pressed(again)));
        check(std::fabs(again.world.physics.position(find_object(again.world, "a")->body).x - 3) < 0.5, "comecou no lugar do editor");
    });
    test("jogo final: as teclas de criar o jogo nao chegam (Tab, F3, F5-F8, F9, as do editor)", [] {
        Controls c;
        c.edit_toggle = c.stats = c.restart_dev = c.undo = c.bring = c.settle = c.grid_toggle = true, c.test_key = 6;
        c.restart = c.photo = c.toggle_pause = true;
        Controls kept = c;
        strip_creation(kept, true);
        check(kept.edit_toggle && kept.restart_dev && kept.test_key == 6, "criando: tudo fica");
        strip_creation(c, false);
        check(!c.edit_toggle && !c.stats && !c.restart_dev && !c.undo && !c.bring && !c.settle && !c.grid_toggle && c.test_key == 0, "jogo final");
        check(c.restart && c.photo && c.toggle_pause, "as do jogo ficam");
    });
}
