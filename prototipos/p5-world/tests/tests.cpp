// Prototype 5 tests, without a screen. Short output: "N ok" or only the failures.
// --cross: the robot walks the whole route (about 1.8 km) and prints the measurements.
// --fingerprint: number that Windows and Linux must repeat (robot walk of 25 s).
#include "commands.h"
#include "scene.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <stdexcept>
#include <string>

namespace {

int failures = 0, total = 0;

void check(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}

void test(const char* name, const std::function<void()>& f) {
    total++;
    try {
        f();
    } catch (const std::exception& e) {
        failures++;
        std::printf("FALHOU %s: %s\n", name, e.what());
    }
}

std::unique_ptr<Game> match_with_robot() {
    std::string error;
    auto j = new_match(P5_GAME, error);
    check(j != nullptr, error);
    j->world.state.robot.active = true;
    return j;
}

Vector3 player(Game& j) { return j.world.physics.position(find_object(j.world, "player")->body); }

struct Walk {
    long steps = 0;
    double avg_ms = 0, worst_ms = 0;
    size_t max_chunks = 0;
};

// Steps until the robot is done (or 'limit'), measuring the simulation time of each step.
Walk walk(Game& j, long limit) {
    Walk w;
    double sum = 0;
    while (w.steps < limit && !j.world.state.robot.done) {
        auto t = std::chrono::steady_clock::now();
        step_once(j);
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
        sum += ms, w.worst_ms = std::fmax(w.worst_ms, ms), w.steps++;
        w.max_chunks = std::max(w.max_chunks, j.world.state.chunks.size());
    }
    w.avg_ms = w.steps ? sum / double(w.steps) : 0;
    return w;
}

}  // namespace

int main(int argc, char** argv) {
    std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "--fingerprint") {
        auto j = match_with_robot();
        for (int i = 0; i < 1500; i++) step_once(*j);
        std::printf("p5 %016llx\n", (unsigned long long)fingerprint(j->world));
        return 0;
    }
    if (mode == "--cross") {
        auto j = match_with_robot();
        Walk w = walk(*j, 60L * 60 * 8);
        Vector3 p = player(*j);
        std::printf("robo: %s em %ld passos (%.0f s de jogo), chegou a x=%.0f z=%.0f\n", j->world.state.robot.done ? "terminou" : "NAO terminou",
                    w.steps, double(w.steps) / 60, p.x, p.z);
        std::printf("simulacao por passo: media %.2f ms, pior %.2f ms; pedacos no maximo %zu; corpos usados %u\n", w.avg_ms,
                    w.worst_ms, w.max_chunks, j->world.state.next_body);
        std::printf("%s\n", j->world.events.recent(3).c_str());
        return j->world.state.robot.done ? 0 : 1;
    }

    test("ilha carrega com o jogador em pe no chao", [] {
        auto j = match_with_robot();
        j->world.state.robot.active = false;
        for (int i = 0; i < 120; i++) step_once(*j);
        Vector3 p = player(*j);
        const double ground = terrain_height(j->world.terrain, p.x, p.z);
        check(p.y > ground && p.y < ground + 1.3, "jogador em y=" + std::to_string(p.y) + ", chao em " + std::to_string(ground));
        check(j->world.state.chunks.size() > 40, "pedacos: " + std::to_string(j->world.state.chunks.size()));
    });
    test("robo anda 300 m sem ficar preso; pedacos e corpos nao acumulam", [] {
        auto j = match_with_robot();
        j->world.robot.route = {{-300, 0}};
        Walk w = walk(*j, 60 * 90);
        check(j->world.state.robot.done, "nao chegou: parou em x=" + std::to_string(player(*j).x));
        check(w.max_chunks < 70, "pedacos demais: " + std::to_string(w.max_chunks));
        check(j->world.state.next_body < 6000, "corpos: " + std::to_string(j->world.state.next_body));
        check(w.avg_ms < 8, "simulacao lenta: media " + std::to_string(w.avg_ms) + " ms por passo");
    });
    test("caminhada do robo repete igual, inclusive voltando no tempo", [] {
        auto a = match_with_robot(), b = match_with_robot();
        for (int i = 0; i < 1200; i++) step_once(*a);
        for (int i = 0; i < 500; i++) step_once(*b);
        Snapshot f = snapshot(b->world);
        b->world.state.robot.active = false;
        for (int i = 0; i < 300; i++) b->queue.push_back({0, 1, "move 0 1"}), step_once(*b);  // desvia para o sul
        restore(b->world, f);
        for (int i = 0; i < 700; i++) step_once(*b);
        check(fingerprint(a->world) == fingerprint(b->world), "voltar no tempo mudou a caminhada");
    });

    if (failures) std::printf("%d de %d falharam\n", failures, total);
    else std::printf("%d ok\n", total);
    return failures ? 1 : 0;
}
