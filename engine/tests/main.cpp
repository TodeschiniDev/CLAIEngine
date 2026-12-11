// Testes da CLAIEngine, sem tela. Saida curta: "N ok" quando passa; so as falhas quando falha.
// --fingerprint: numeros que Windows e Linux precisam repetir.  --measure: custo por passo.
#include "support.h"
#include "detmath.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <stdexcept>
#include <string>

void tests_replay();  // test_replay.cpp
void tests_line_endings();  // test_replay.cpp
void tests_create();  // test_create.cpp
void tests_place();  // test_create.cpp
uint64_t fingerprint_create();  // test_create.cpp
void tests_navigation();  // test_navigation.cpp
void tests_values();  // test_values.cpp
void tests_audio();  // test_audio.cpp
void tests_match();  // test_match.cpp
void tests_terrain();  // test_terrain.cpp
void tests_models();  // test_models.cpp
void tests_character();  // test_character.cpp
void tests_locomotion();  // test_locomotion.cpp
void tests_editor();  // test_editor.cpp
void tests_sculpt();  // test_sculpt.cpp
void tests_roads();  // test_roads.cpp
void tests_gizmo();  // test_gizmo.cpp
void tests_junctions();  // test_junctions.cpp
void tests_roundabout();  // test_roundabout.cpp
void tests_water();  // test_water.cpp
void tests_sidewalk();  // test_sidewalk.cpp
void tests_bumps();  // test_bumps.cpp
void tests_road_look();  // test_road_look.cpp
void tests_relief();     // test_relief.cpp
void tests_patrol();     // test_patrol.cpp
void tests_probe();      // test_probe.cpp
void tests_controls();   // test_controls.cpp
uint64_t fingerprint_terrain();  // test_terrain.cpp
uint64_t fingerprint_navigation();  // test_navigation.cpp
void tests_graphics();  // test_graphics.cpp
int reference_photos(const std::string& mode);  // test_graphics.cpp
void record_example();  // test_replay.cpp

namespace {

// Erro relativo (ou absoluto perto de zero) entre a nossa funcao e a do sistema.
void compare(const char* name, double (*ours)(double), double (*reference_fn)(double), double from, double to,
              double tolerance) {
    for (int i = 0; i <= 20000; i++) {
        double x = from + (to - from) * i / 20000.0;
        double a = ours(x), b = reference_fn(x);
        double error = std::fabs(a - b) / (std::fabs(b) > 1 ? std::fabs(b) : 1);
        check(error <= tolerance, std::string(name) + "(" + num(x) + ") = " + num(a) + ", sistema " + num(b));
    }
}

uint64_t fnv(uint64_t h, double v) {
    unsigned char b[8];
    std::memcpy(b, &v, 8);
    for (unsigned char c : b) h = (h ^ c) * 1099511628211ull;
    return h;
}

uint64_t fingerprint_math() {
    uint64_t h = 1469598103934665603ull;
    for (int i = -5000; i <= 5000; i++) {
        double x = i * 0.0137;
        h = fnv(h, mat::sin(x * 10));
        h = fnv(h, mat::cos(x * 10));
        h = fnv(h, mat::tan(x));
        h = fnv(h, mat::atan2(x, 0.7 - x));
        h = fnv(h, mat::asin(x / 70));
        h = fnv(h, mat::acos(x / 70));
        h = fnv(h, mat::exp(x * 7));
        h = fnv(h, mat::log(std::fabs(x) * 100 + 1e-9));
        h = fnv(h, mat::power(std::fabs(x) + 0.5, x));
    }
    return h;
}

uint64_t simulate(long steps, uint64_t seed = 0) {
    Game j;
    load_default(j);
    if (seed) j.world.state.rng.s = seed;
    for (long i = 0; i < steps; i++) step(j.scripts, j.world);
    return fingerprint(j.world);
}

double ms_since(std::chrono::steady_clock::time_point t) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
}

void measure() {
    Game j;
    j.scripts.run_text(
        "behavior('empurrador', function(eu)\n"
        "  local x, y, z = game.position(eu)\n"
        "  if game.on_ground(eu) and game.random() < 0.01 then game.impulse(eu, -x * 0.1, 3, -z * 0.1) end\n"
        "end)\n"
        "ground {}\n"
        "for i = 0, 24 do for k = 0, 19 do\n"
        "  box { name = 'c'..i..'_'..k, x = i * 1.2 - 15, y = 0.5, z = k * 1.2 - 12, behavior = 'empurrador' }\n"
        "end end\n",
        "medir.lua", j.world);
    const int N = 300;
    double lua = 0, physics = 0;
    for (int i = 0; i < N; i++) {
        auto t = std::chrono::steady_clock::now();
        j.scripts.run(j.world);
        lua += ms_since(t);
        t = std::chrono::steady_clock::now();
        j.world.physics.step(STEP_SECONDS);
        physics += ms_since(t);
    }
    auto t = std::chrono::steady_clock::now();
    Snapshot f;
    for (int i = 0; i < 100; i++) f = snapshot(j.world);
    double photo = ms_since(t) / 100;
    t = std::chrono::steady_clock::now();
    for (int i = 0; i < 100; i++) restore(j.world, f);
    double restore_ms = ms_since(t) / 100;
    std::printf("500 objetos com comportamento, por passo: lua %.3f ms, fisica %.3f ms (orcamento 16,7 ms)\n", lua / N,
                physics / N);
    std::printf("foto: %zu KB, salvar %.3f ms, restaurar %.3f ms\n", f.physics.size() / 1024, photo, restore_ms);
}

}  // namespace

int main(int argc, char** argv) {
    std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "--fingerprint") {
        std::printf("physics %016llx math %016llx create %016llx navigation %016llx terrain %016llx\n",
                    (unsigned long long)simulate(1200), (unsigned long long)fingerprint_math(),
                    (unsigned long long)fingerprint_create(), (unsigned long long)fingerprint_navigation(),
                    (unsigned long long)fingerprint_terrain());
        return 0;
    }
    if (mode == "--update-photos" || mode == "--differences") return reference_photos(mode);
    if (mode == "--record-example") return record_example(), 0;
    if (mode == "--measure") {
        measure();
        return 0;
    }

    // --- matematica propria ---
    test("seno e cosseno proximos aos do sistema", [] {
        compare("sen", mat::sin, [](double x) { return std::sin(x); }, -100, 100, 1e-14);
        compare("cos", mat::cos, [](double x) { return std::cos(x); }, -100, 100, 1e-14);
        compare("tan", mat::tan, [](double x) { return std::tan(x); }, -1.5, 1.5, 1e-14);
    });
    test("arcos proximos aos do sistema", [] {
        compare("atan", mat::atan, [](double x) { return std::atan(x); }, -50, 50, 1e-14);
        compare("asen", mat::asin, [](double x) { return std::asin(x); }, -1, 1, 1e-14);
        compare("acos", mat::acos, [](double x) { return std::acos(x); }, -1, 1, 1e-14);
        check(std::fabs(mat::atan2(-1, -1) - std::atan2(-1.0, -1.0)) < 1e-15, "atan2 3o quadrante");
    });
    test("exp e log proximos aos do sistema", [] {
        compare("exp", mat::exp, [](double x) { return std::exp(x); }, -700, 700, 1e-13);
        compare("log", mat::log, [](double x) { return std::log(x); }, 1e-6, 1e6, 1e-14);
    });
    test("potencia: casos que importam", [] {
        check(mat::power(2, 10) == 1024 && mat::power(-2, 3) == -8 && mat::power(2, -2) == 0.25, "inteiros");
        check(mat::power(9, 0.5) == 3 && std::isnan(mat::power(-2, 0.5)), "raiz");
        check(std::fabs(mat::power(2, 0.75) - std::pow(2.0, 0.75)) < 1e-14, "fracionario");
        check(mat::sin(0) == 0 && mat::cos(0) == 1 && mat::exp(0) == 1 && mat::log(1) == 0, "valores exatos");
        check(std::isnan(mat::sin(INFINITY)) && std::isnan(mat::log(-1)), "valores invalidos");
    });
    test("Lua usa a matematica propria (math.sin e ^)", [] {
        Game j;
        j.scripts.run_text("assert(math.sin(1) == " + num(mat::sin(1)) + ")\n" + "assert(2^0.75 == " +
                                  num(mat::power(2, 0.75)) + ")\nassert(math.exp(1) == " + num(mat::exp(1)) + ")",
                              "t.lua", j.world);
    });

    // --- fisica 3D ---
    test("fase carrega os objetos", [] {
        Game j;
        load_default(j);
        check(contains(respond(j, "objects"), "60 objetos: ground caixa_0_-1_-1"), respond(j, "objects"));
    });
    test("pilha fica de pe e bolas caem e param", [] {
        Game j;
        load_default(j);
        respond(j, "step 900");
        Vector3 top = j.world.physics.position(find_object(j.world, "caixa_4_0_0")->body);
        check(top.y > 4.0, "a pilha caiu: topo em y=" + num(top.y));
        Vector3 b = j.world.physics.position(find_object(j.world, "bola_1")->body);
        check(b.y < 6.0 && b.y > 0, "bola_1 em y=" + num(b.y));
    });
    test("pulador pula sozinho (comportamento em Lua)", [] {
        Game j;
        load_default(j);
        uint32_t c = find_object(j.world, "pulador")->body;
        double tallest = 0;
        for (int i = 0; i < 1800; i++) {
            step(j.scripts, j.world);
            tallest = std::fmax(tallest, j.world.physics.position(c).y);
        }
        check(tallest > 1.0, "altura maxima " + num(tallest));
    });
    test("mesma partida duas vezes da o mesmo resultado", [] { check(simulate(1200) == simulate(1200), "impressoes diferentes"); });
    test("semente diferente muda a partida", [] { check(simulate(1200) != simulate(1200, 99), "impressoes iguais"); });
    test("salvar e restaurar refaz igual (inclusive a fisica)", [] {
        Game j;
        load_default(j);
        respond(j, "step 200");
        respond(j, "save");
        respond(j, "step 600");
        std::string before = respond(j, "fingerprint");
        check(respond(j, "restore") == "restaurado para o passo 200", "restore");
        respond(j, "step 600");
        check(respond(j, "fingerprint") == before, before + " vs " + respond(j, "fingerprint"));
    });

    // --- Lua trancado e conversa ---
    test("Lua sem os, io, require, load nem math.random", [] {
        Game j;
        j.scripts.run_text("assert(os == nil and io == nil and require == nil and debug == nil)\n"
                              "assert(math.random == nil and load == nil and coroutine == nil)",
                              "t", j.world);
    });
    test("global nova e estado escondido dao erro que ensina", [] {
        Game j;
        std::string e = error_of([&] { j.scripts.run_text("contador = 1", "t.lua", j.world); });
        check(contains(e, "t.lua:1:") && contains(e, "'contador' nao e permitida"), e);
        e = error_of([&] { j.scripts.run_text("local n = 0\nbehavior('c', function() n = n + 1 end)", "t.lua", j.world); });
        check(contains(e, "usa a variavel 'n' de fora") && contains(e, "<const>"), e);
    });
    test("fase com erro explica", [] {
        Game j;
        std::string e = error_of([&] { j.scripts.run_text("box { y = 1 }", "f.lua", j.world); });
        check(contains(e, "f.lua:1:") && contains(e, "objeto sem nome. Exemplo: box {"), e);
        e = error_of([&] { j.scripts.run_text("sphere { name = 'a', radius = 0 }", "f.lua", j.world); });
        check(contains(e, "'radius' precisa ser maior que zero"), e);
    });
    test("perguntas com resposta curta", [] {
        Game j;
        load_default(j);
        check(respond(j, "where pulador") == "pulador x=5.00 y=1.00 z=0.00 vel=0.00,0.00,0.00", respond(j, "where pulador"));
        respond(j, "step 600");
        check(contains(respond(j, "where caixa_0_0_0"), "apoiado"), respond(j, "where caixa_0_0_0"));
        check(contains(respond(j, "where dragao"), "Use 'objetos'"), "objeto inexistente");
    });

    tests_replay();
    tests_line_endings();
    tests_create();
    tests_place();
    tests_navigation();
    tests_values();
    tests_audio();
    tests_match();
    tests_terrain();
    tests_models();
    tests_locomotion();
    tests_editor();
    tests_sculpt();
    tests_roads();
    tests_gizmo();
    tests_junctions();
    tests_roundabout();
    tests_water();
    tests_sidewalk();
    tests_bumps();
    tests_road_look();
    tests_relief();
    tests_patrol();
    tests_probe();
    tests_controls();
    tests_character();
    tests_graphics();

    if (failures) std::printf("%d de %d falharam\n", failures, total);
    else std::printf("%d ok\n", total);
    return failures ? 1 : 0;
}
