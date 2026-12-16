// Which clip a character plays (locomotion.h): pure logic, no files, runs everywhere.
#include "locomotion.h"
#include "support.h"

namespace {

ClipTable rifle_clips() {
    ClipTable t;
    t["idle"] = {2, 0, true}, t["walk"] = {1, 1.4f, true}, t["run"] = {0.7f, 4.5f, true};
    t["armed_idle"] = {2.1f, 0, true}, t["armed_walk"] = {1, 1.5f, true}, t["armed_run"] = {0.5f, 4, true};
    t["armed_sprint"] = {0.5f, 6.5f, true};
    t["armed_crouch_idle"] = {2, 0, true}, t["armed_crouch_walk"] = {1, 1.2f, true}, t["armed_down"] = {1.5f, 0, false};
    t["armed_jump_up"] = {0.53f, 0, false}, t["armed_jump_loop"] = {1, 0, true}, t["armed_jump_land"] = {0.67f, 0, false};
    return t;
}

}  // namespace

void tests_locomotion() {
    test("escolha da animacao: parado, andando, correndo, disparada; com e sem a arma", [] {
        Archetype a;
        const ClipTable t = rifle_clips();
        Locomotion l;
        auto pick = [&](float speed, bool armed) { return l.choose(a, t, Motion{speed, 0, 0, 0, 1.0f / 60, armed}).clip; };
        check(pick(0, false) == "idle" && pick(1.3f, false) == "walk" && pick(5, false) == "run", "sem arma: " + pick(1.3f, false));
        check(pick(0, true) == "armed_idle" && pick(1.5f, true) == "armed_walk" && pick(4, true) == "armed_run" &&
                  pick(7, true) == "armed_sprint",
              "com arma a 7 m/s: " + pick(7, true));
        const ClipChoice c = l.choose(a, t, Motion{2, 0, 0, 0, 1.0f / 60, true});
        check(c.clip == "armed_walk" && c.rate > 1.2f && c.rate <= 1.6f, c.clip + " no ritmo " + num(c.rate));
    });
    test("sem arma, andar ligeiro nao e corrida em camera lenta: um passo do meio, ou o andar mais rapido", [] {
        Archetype a;
        ClipTable t = rifle_clips();
        Locomotion l;
        auto pick = [&](float speed) { return l.choose(a, t, Motion{speed, 0, 0, 0, 1.0f / 60, false}); };
        check(pick(2.7f).clip == "walk", "sem o passo do meio: " + pick(2.7f).clip);
        t["jog"] = {1, 1.9f, true}, t["sprint"] = {0.6f, 6.8f, true};
        for (float v : {1.2f, 2.0f, 2.7f, 3.3f, 4.0f, 5.0f, 6.0f, 7.0f}) check(pick(v).rate >= 0.79f, num(v) + " m/s: " + pick(v).clip + " a " + num(pick(v).rate));
        check(pick(2.7f).clip == "jog" && pick(6).clip == "sprint", pick(2.7f).clip + ", " + pick(6).clip);
    });
    test("o passo do meio e so de maos vazias e em pe; encostado, depressa, anda de lado (a arma entrava no corpo)", [] {
        Archetype a;
        ClipTable t = rifle_clips();
        t["jog"] = {1, 1.9f, true}, t["crouch_walk"] = {1, 1.2f, true}, t["armed_walk_left"] = {1, 1.4f, true};
        Locomotion l;
        auto pick = [&](float speed, bool armed, const char* stance, bool side) {
            return l.choose(a, t, Motion{speed, 0, 0, 0, 1.0f / 60, armed, stance, "", 1, side, side ? -1.5708f : 0}).clip;
        };
        check(pick(2.7f, false, "", false) == "jog", "maos vazias: " + pick(2.7f, false, "", false));
        for (float v : {1.5f, 2.2f, 2.7f, 3.5f}) check(pick(v, true, "", false).rfind("armed_", 0) == 0, num(v) + " com a arma: " + pick(v, true, "", false));
        check(pick(2, false, "crouch", false) == "crouch_walk", "agachado: " + pick(2, false, "crouch", false));
        check(pick(3.5f, true, "", true) == "armed_walk_left", "de lado: " + pick(3.5f, true, "", true));
    });
    test("postura e pose: agachado usa os clipes crouch_ (sem um, o normal); caido toca uma vez e fica", [] {
        Archetype a;
        const ClipTable t = rifle_clips();
        Locomotion l;
        auto pick = [&](float speed, const char* stance, const char* pose) {
            return l.choose(a, t, Motion{speed, 0, 0, 0, 1.0f / 60, true, stance, pose});
        };
        check(pick(0, "crouch", "").clip == "armed_crouch_idle" && pick(1.2f, "crouch", "").clip == "armed_crouch_walk", "agachado");
        check(pick(4, "crouch", "").clip == "armed_run", "correndo agachado sem clipe: o normal");
        const ClipChoice d = pick(3, "", "down");
        check(d.clip == "armed_down" && !d.loop, "caido: " + d.clip);
        check(pick(0, "", "missing").clip == "armed_idle", "pose sem clipe: o normal");
    });
    test("mirando: o clipe segue para que lado anda (direita, tras...); sem o clipe, o de frente", [] {
        Archetype a;
        ClipTable t = rifle_clips();
        t["armed_walk_right"] = {1, 1.4f, true}, t["armed_walk_backward"] = {1, 1.4f, true};
        Locomotion l;
        auto pick = [&](float way, bool strafing) { return l.choose(a, t, Motion{1.5f, 0, 0, 0, 1.0f / 60, true, "", "", 1, strafing, way}).clip; };
        check(pick(1.5f, true) == "armed_walk_right" && pick(-3.1f, true) == "armed_walk_backward", pick(1.5f, true));
        check(pick(0, true) == "armed_walk" && pick(-1.5f, true) == "armed_walk" && pick(1.5f, false) == "armed_walk", pick(-1.5f, true));
    });
    test("pulo em tres partes: subindo, no ar, aterrissando (e correndo corta a aterrissagem)", [] {
        Archetype a;
        const ClipTable t = rifle_clips();
        Locomotion l;
        const float dt = 1.0f / 60;
        check(l.choose(a, t, Motion{0, 4, 0.1f, 1, dt, true}).clip == "armed_jump_up", "subindo");
        check(l.choose(a, t, Motion{0, -2, 0.5f, 1, dt, true}).clip == "armed_jump_loop", "caindo");
        const ClipChoice land = l.choose(a, t, Motion{0, 0, 0, 0, dt, true});
        check(land.clip == "armed_jump_land" && !land.loop, "ao tocar o chao: " + land.clip);
        check(l.choose(a, t, Motion{0, 0, 0, 0, dt, true}).clip == "armed_jump_land", "continua aterrissando");
        check(l.choose(a, t, Motion{4, 0, 0, 0, dt, true}).clip == "armed_run", "correndo sai da aterrissagem");
        check(l.choose(a, t, Motion{0, 0, 0.1f, 0.5f, dt, false}).clip == "idle", "desnivel curto nao e pulo");
        check(l.choose(a, t, Motion{5, 2.5f, 0.3f, 0.12f, dt, true}).clip == "armed_run", "subir meio-fio correndo nao e pulo");
    });
}
