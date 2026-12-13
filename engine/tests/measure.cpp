// tests --measure: cost per step, of a snapshot and of the time bar (times depend on the machine).
#include "rewind.h"
#include "support.h"
#include <chrono>
#include <cstdio>
#include <string>

namespace {

double ms_since(std::chrono::steady_clock::time_point t) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
}

// The time bar on a big map: 300 steps kept (rewind.h), mostly standing pieces.
void measure_rewind(int pieces) {
    Game j;
    j.scripts.run_text("ground {}\nfor i = 0, " + std::to_string(pieces - 1) + " do\n"
                       "  box { name = 'placed_'..i, x = i % 70 * 3, y = 0.5, z = i // 70 * 3, movable = false }\nend\n"
                       "for i = 0, 29 do sphere { name = 's'..i, x = i * 3, y = 4, z = -5 } end\n",
                       "rewind.lua", j.world);
    Rewind r;
    for (int i = 0; i < 300; i++) step_once(j), remember(r, j);
    double physics = 0;
    for (const auto& [step, s] : r.past) physics += double(s.physics.size());
    auto t = std::chrono::steady_clock::now();
    for (int i = 0; i < 100; i++) remember(r, (step_once(j), j));
    const double with = ms_since(t) / 100;
    t = std::chrono::steady_clock::now();
    for (int i = 0; i < 100; i++) step_once(j);
    const double without = ms_since(t) / 100;
    std::printf("voltar no tempo, %d pecas: fisica %.1f MB, objetos (sem textos e valores) %.1f MB, guardar %.2f ms por passo\n",
                pieces, physics / 1e6, 300.0 * double(j.world.state.objects.size() * sizeof(Object)) / 1e6, with - without);
}

}  // namespace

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
    for (int pieces : {135, 1000, 4000}) measure_rewind(pieces);
}
