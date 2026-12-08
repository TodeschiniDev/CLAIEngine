// Testes de entradas, registros e replay.
#include "support.h"
#include <filesystem>
#include <fstream>
#include <iterator>

void tests_replay() {
    test("input vale no passo seguinte e vira registro", [] {
        Game j;
        load_default(j);
        respond(j, "step 30");
        check(contains(respond(j, "input 1 jump"), "vale no passo 30"), "fila");
        double before = j.world.physics.position(find_object(j.world, "heroi")->body).y;
        respond(j, "step 10");
        check(j.world.physics.position(find_object(j.world, "heroi")->body).y > before + 0.3, "heroi nao subiu");
        respond(j, "input 1 voar");
        respond(j, "step");
        std::string r = respond(j, "log 2");
        check(contains(r, "[30] heroi pulou") && contains(r, "[40] comando desconhecido para o heroi: 'voar'"), r);
    });
    test("input errada explica o formato", [] {
        Game j;
        check(contains(respond(j, "input 9 pular"), "jogador 1 a 8"), "jogador 9");
        check(contains(respond(j, "input 1"), "falta o comando"), "sem comando");
    });
    auto match = [](Game& j) {
        load_default(j);
        respond(j, "step 50");
        respond(j, "input 1 move 1 0");
        respond(j, "step 70");
        respond(j, "input 1 jump");
        respond(j, "step 200");
    };
    test("replay da partida confere", [&] {
        Game j;
        match(j);
        std::string r = verify(from_text(to_text(j.recording)), CLAI_TEST_DATA);
        check(r == "replay ok: 320 passos, 2 entradas, 5 marcas conferidas", r);
    });
    test("replay com entrada trocada aponta onde divergiu", [&] {
        Game j;
        match(j);
        Recording g = from_text(to_text(j.recording));
        g.inputs[1].command = "move 0 1";  // passo 120
        std::string r = verify(g, CLAI_TEST_DATA);
        check(r == "replay divergiu entre os passos 120 e 180 (fase igual: a simulacao nao repetiu)", r);
    });
    test("replay de outra versao da fase avisa", [&] {
        Game j;
        match(j);
        j.recording.level ^= 1;
        check(contains(verify(j.recording, CLAI_TEST_DATA), "a fase mudou desde a gravacao"), "level");
    });
    test("restaurar corta a gravacao e o replay continua valido", [] {
        Game j;
        load_default(j);
        respond(j, "step 100");
        respond(j, "save");
        respond(j, "input 1 jump");
        respond(j, "step 100");
        respond(j, "restore");
        respond(j, "input 1 move 0 1");
        respond(j, "step 100");
        check(j.recording.inputs.size() == 1 && j.recording.inputs[0].command == "move 0 1", "gravacao nao cortou");
        std::string r = verify(j.recording, CLAI_TEST_DATA);
        check(contains(r, "replay ok: 200 passos, 1 entradas"), r);
    });
    test("arquivo de replay com erro explica a linha", [] {
        std::string e = error_of([] { from_text("version 1\nlevel 00ff\ninput 5 1\nfinish 10\n"); });
        check(e == "linha 3: input sem comando", e);
        e = error_of([] { from_text("version 2\n"); });
        check(contains(e, "version 2 nao suportada"), e);
        e = error_of([] { from_text("version 1\nvoar 3\n"); });
        check(contains(e, "'voar' desconhecido"), e);
    });
    test("replay de exemplo (gravado no Windows) confere tambem aqui", [] {
        Game j;
        load_default(j);
        std::string r = respond(j, "replay example");
        check(contains(r, "replay ok"), r);
    });

}

// Grava data/replays/example.txt (rodar no Windows; o Linux do GitHub precisa reproduzir igual).
void record_example() {
    Game j;
    load_default(j);
    const char* route[][2] = {{"40", "move 1 0"}, {"90", "jump"}, {"150", "move 0 -1"}, {"200", "jump"}, {"260", "move -1 1"}};
    for (auto& r : route) {
        respond(j, std::string("step ") + std::to_string(std::stol(r[0]) - long(j.world.state.step)));
        respond(j, std::string("input 1 ") + r[1]);
    }
    respond(j, "step 140");
    std::printf("%s\n", respond(j, "record_replay example").c_str());
}

void tests_line_endings() {
    test("fim de linha do Windows nao muda a impressao da fase", [] {
        namespace fs = std::filesystem;
        std::string folder = std::string(CLAI_FAILED_PHOTOS) + "/crlf";
        fs::create_directories(folder);
        for (const char* a : {"/level.lua", "/behaviors.lua"}) {
            std::ifstream e(std::string(CLAI_TEST_DATA) + a, std::ios::binary);
            std::string t((std::istreambuf_iterator<char>(e)), {}), crlf;
            for (char c : t)
                if (c != '\r') crlf += (c == '\n' ? std::string("\r\n") : std::string(1, c));
            std::ofstream(folder + a, std::ios::binary) << crlf;
        }
        Game a, b;
        load_default(a);
        load(b, folder);
        check(a.recording.level == b.recording.level, "impressoes diferentes");
    });
}
