// Testes da partida inteira: tuning.lua, fim, textos por idioma, ceu que muda, menus.
#include "support.h"
#include "scene.h"
#include "menu.h"
#include "editor.h"
#include <filesystem>
#include <cmath>
#include <fstream>

namespace {

void simulate(Game& j, const char* source) { j.scripts.run_text(source, "t.lua", j.world); }

// Fake game folder, with or without tuning.lua.
std::string game_folder(const char* name, const char* tuning) {
    std::string p = std::string(CLAI_FAILED_PHOTOS) + "/" + name;
    std::filesystem::create_directories(p);
    std::ofstream(p + "/behaviors.lua") << "behavior('v', function(eu) "
                                                "game.impulse(eu, game.tuning('VELOCIDADE'), 0, 0) end)";
    std::ofstream(p + "/level.lua") << "ground {} sphere { name = 'a', y = 0.5, behavior = 'v' }";
    if (tuning) std::ofstream(p + "/tuning.lua") << tuning;
    else std::filesystem::remove(p + "/tuning.lua");
    return p;
}

}  // namespace

void tests_match() {
    test("tuning.lua: o jogo le, e mudar muda a impressao da fase", [] {
        Game a, b;
        load(a, game_folder("ajustes_a", "tuning { VELOCIDADE = 1 }"));
        load(b, game_folder("ajustes_b", "tuning { VELOCIDADE = 2 }"));
        step_once(a), step_once(b);
        check(b.world.physics.velocity(find_object(b.world, "a")->body).x > a.world.physics.velocity(find_object(a.world, "a")->body).x,
               "ajuste nao chegou ao comportamento");
        check(a.recording.level != b.recording.level, "replay nao perceberia ajustes diferentes");
    });
    test("tunable{}: o dono ganha do jogo; o editor muda na hora e grava so o que difere; testes voltam ao jogo", [] {
        Game j;
        j.scripts.run_text("tuning { SPEED = 3, OTHER = 1 }", "tuning.lua", j.world);
        j.scripts.run_text("tunable { group = 'Jogador', name = 'SPEED', value = 6, min = 1, max = 10, text = 'correndo' }\n"
                           "tunable { group = 'Jogador', name = 'JUMP', value = 5, min = 1, max = 9, text = 'pulo' }", "level.lua", j.world);
        check(j.world.tuning["SPEED"].number == 3 && j.world.tuning["JUMP"].number == 5, "o do dono vale; o resto, o do jogo");
        Editor e;
        check(e.run("tune JUMP 7", j.world).ok && j.world.tuning["JUMP"].number == 7 && e.tuning_changed, "tune");
        check(!e.run("tune JUMP 20", j.world).ok && !e.run("tune NADA 1", j.world).ok, "fora da faixa / nome errado");
        const std::string f = tuning_file(j.world);
        check(f.find("SPEED = 3") != std::string::npos && f.find("JUMP = 7") != std::string::npos &&
                  f.find("OTHER = 1") != std::string::npos, f);
        check(e.run("tune_reset SPEED", j.world).ok && tuning_file(j.world).find("SPEED") == std::string::npos, "voltar um");
        reset_tuning(j.world);
        check(j.world.tuning["JUMP"].number == 5, "testes: numeros do jogo");
    });
    test("ajuste com nome errado explica", [] {
        Game j;
        std::string e = error_of([&] {
            load(j, game_folder("ajustes_c", "tuning { VELOCIDAD = 1 }"));
            step_once(j);
        });
        check(contains(e, "ajuste 'VELOCIDADE' nao existe"), e);
    });
    test("game.finish: vale o primeiro, entra na foto e na impressao", [] {
        Game j;
        simulate(j, "behavior('f', function(eu) local p = game.step() "
                 "if p == 3 then game.finish('amanheceu') end if p == 5 then game.finish('apagou') end end) "
                 "ground {} box { name = 'f', y = 0.5, fixed = true, behavior = 'f' }");
        j.world.loading = false;
        Snapshot f = snapshot(j.world);
        for (int i = 0; i < 8; i++) step_once(j);
        check(j.world.state.finish == "amanheceu", "fim: " + j.world.state.finish);
        check(contains(j.world.events.recent(3), "fim da partida: amanheceu"), j.world.events.recent(3));
        uint64_t has_end = fingerprint(j.world);
        restore(j.world, f);
        check(j.world.state.finish.empty() && fingerprint(j.world) != has_end, "restaurar nao desfez o fim");
    });
    test("textos por idioma: cai no portugues, depois na chave", [] {
        Game j;
        simulate(j, "strings { pt = { a = 'Amanheceu', b = 'Só pt' }, en = { a = 'Dawn' } }");
        j.world.strings.language = "en";
        check(j.world.strings("a") == "Dawn" && j.world.strings("b") == "Só pt" && j.world.strings("c") == "c", "traducao");
        check(j.world.strings.has("b") && !j.world.strings.has("c"), "tem()");
    });
    test("ceu muda com o tempo e luz de objeto sumido apaga", [] {
        Game j;
        simulate(j, "environment { sky = { 0, 0, 0 }, ambient = 0 } change_environment { from = 1, to = 3, sky = { 1, 0.5, 0 }, "
                 "ambient = 0.4 } ground {} sphere { name = 'l', y = 1 } light { object = 'l' } light { x = 1 }");
        j.world.loading = false;
        check(build_lighting(j.world).sky[0] == 0 && build_lighting(j.world).point_count == 2, "comeco");
        j.world.state.step = 120;  // 2 s: metade
        Lighting l = build_lighting(j.world);
        check(std::fabs(l.sky[0] - 0.5f) < 1e-5f && std::fabs(l.ambient_light - 0.2f) < 1e-5f, "metade: " + num(l.sky[0]));
        j.world.state.step = 600;
        check(build_lighting(j.world).sky[1] == 0.5f, "finish");
        j.world.to_destroy.push_back("l");
        apply_requests(j.world);
        check(build_lighting(j.world).point_count == 1, "luz do objeto sumido continuou acesa");
    });
    test("menus: inicio, pausa e fim pelos controles", [] {
        Game j;
        simulate(j, "start_menu { title = 'titulo', options = { { 'um', 'jogadores 1' }, { 'dois', 'jogadores 2' } } }");
        Menus m;
        m.show_start(j.world.start_menu);
        check(m.describe(j.world.strings) == "titulo: [um] dois Sair", m.describe(j.world.strings));
        Controls c;
        c.menu_down = true;
        m.handle(c);
        c = Controls{}, c.confirm = true;
        check(m.handle(c) == "play jogadores 2" && !m.is_open(), "escolha do inicio");
        m.show_pause();
        c = Controls{}, c.menu_up = true;
        m.handle(c);  // wraps from first to last
        check(m.describe(j.world.strings) == "Pausado: Continuar Recomeçar Invadir base [Sair]", m.describe(j.world.strings));
        c = Controls{}, c.toggle_pause = true;
        check(m.handle(c) == "resume" && !m.is_open(), "pausa nao fechou com a mesma tecla");
        m.show_finish("amanheceu");
        check(m.choose(1) == "start_menu", "fim: play de novo");
        m.show_pause(true);
        check(m.describe(j.world.strings) == "Pausado: [Continuar] Recomeçar Sair da invasão Sair" && m.choose(3) == "invade_off", "pausa na invasao");
        m.show_finish("mission_done", "", true);
        check(contains(m.describe(j.world.strings), "Jogar de novo] Sair da invasão Sair"), m.describe(j.world.strings));
        m.show_list("invade_which", {{"valley", "invade_base valley"}});
        c = Controls{}, c.toggle_pause = true;
        check(m.describe(j.world.strings) == "Qual base?: [valley] Voltar" && m.handle(c) == "resume" && !m.is_open(), "lista: Esc volta ao jogo");
        Font f;
        f.load(CLAI_FONT);
        m.show_finish("amanheceu");
        Overlay t = m.draw(j.world.strings, f, 640, 400);
        check(t.texts.size() == 3 && t.texts[1].text == "> Jogar de novo <", "desenho do menu");
    });
}
