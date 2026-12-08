// Testes de som sem caixa de som: receitas, sons gerados (medidos em numeros) e game.sound.
#include "support.h"
#include "synth.h"
#include "audio.h"
#include <cmath>

namespace {

const char* BELL = R"(
sound { name = "sino", frequency = 440, duration = 1, volume = 0.2 }
sound { name = "mar", kind = "noise", duration = 2, volume = 0.05, smooth = 0.97, loop = true }
behavior("sineiro", function(eu)
  if game.step() % 30 == 0 then game.sound("sino") end
end)
ground {}
box { name = "s", y = 0.5, fixed = true, behavior = "sineiro" }
)";

// Quanto o som "treme" de uma amostra para a outra (agudo treme mais), relativo ao volume.
double roughness(const std::vector<float>& a) {
    double s = 0;
    for (size_t i = 1; i < a.size(); i++) s += std::fabs(double(a[i]) - a[i - 1]);
    return s / double(a.size()) / rms(a);
}

}  // namespace

void tests_audio() {
    test("sound{} e game.sound: anota o que tocou", [] {
        Game j;
        j.scripts.run_text(BELL, "sino.lua", j.world);
        j.world.loading = false;
        for (int i = 0; i < 61; i++) step_once(j);
        check(j.world.sound_recipes.size() == 2 && j.world.pending_sounds.size() == 3, "sons pendentes errados");
        std::string r = respond(j, "sounds");
        check(contains(r, "passo 0 sino; passo 30 sino; passo 60 sino"), r);
    });
    test("tom: duracao, volume e se apaga", [] {
        SoundRecipe r;
        r.frequency = 440, r.duration = 1, r.volume = 0.2;
        auto a = synthesize(r);
        check(a.size() == size_t(SAMPLE_RATE), "amostras: " + std::to_string(a.size()));
        float peak = 0, finish = 0;
        for (size_t i = 0; i < a.size(); i++) peak = std::fmax(peak, std::fabs(a[i])), finish = i > a.size() * 9 / 10 ? std::fmax(finish, std::fabs(a[i])) : finish;
        check(peak <= 0.2f && peak > 0.15f && finish < 0.02f, "pico " + num(peak) + " fim " + num(finish));
    });
    test("ruido: suave e mais grave; laco emenda sem estalo", [] {
        SoundRecipe r;
        r.kind = "noise", r.duration = 2, r.volume = 0.1, r.loop = true, r.smooth = 0.5;
        auto noise = synthesize(r);
        r.smooth = 0.97;
        auto sea = synthesize(r);
        check(roughness(sea) < roughness(noise) / 3, "suave nao abafou");
        double gap = std::fabs(double(sea.front()) - sea.back()), typical = roughness(sea) * rms(sea);
        check(gap < typical * 4, "estalo na emenda: " + num(gap) + " (tipico " + num(typical) + ")");
        check(rms(sea) > 0.02 && rms(sea) < 0.04, "volume do mar " + num(rms(sea)));
    });
    test("erros claros de som", [] {
        Game j;
        j.scripts.run_text("behavior('x', function(eu) game.sound('nada') end) ground {} "
                              "box { name = 'x', y = 1, behavior = 'x' }", "f.lua", j.world);
        j.world.loading = false;
        std::string e = error_of([&] { step_once(j); });
        check(contains(e, "nao ha som chamado 'nada'"), e);
        e = error_of([&] { j.scripts.run_text("sound { name = 'a' }", "f.lua", j.world); });
        check(contains(e, "sound{} so pode aparecer na fase"), e);
    });
    test("sem caixa de som aberta, tocar nao quebra", [] {
        Audio s;
        SoundRecipe r;
        r.name = "a";
        s.recipes({r});
        s.play("a");
        s.play("inexistente");
    });
}
