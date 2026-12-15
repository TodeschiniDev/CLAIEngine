// Sound tests without a device: recipes, generated sounds (measured in numbers), game.sound.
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

// How much the sound "shakes" sample to sample (high pitch shakes more), relative to volume.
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
    test("som em partes: cada uma na sua hora; a nota que desce", [] {
        Game j;
        j.scripts.run_text("sound { name = 'tiro', reach = 40, parts = { { kind = 'noise', duration = 0.1, volume = 0.5 }, "
                           "{ at = 0.3, frequency = 200, slide = 50, duration = 0.2, volume = 0.5 } } }", "f.lua", j.world);
        const SoundRecipe& r = j.world.sound_recipes.at(0);
        check(r.parts.size() == 2 && r.reach == 40 && r.parts[1].slide == 50, "lido");
        auto a = synthesize(r);
        check(std::abs(double(a.size()) / SAMPLE_RATE - 0.5) < 0.01, "duracao " + num(double(a.size()) / SAMPLE_RATE));
        check(a[size_t(0.2 * SAMPLE_RATE)] == 0 && rms(a) > 0.02, "silencio entre as partes");
    });
    test("som com lugar: do lado certo, mais baixo e abafado de longe", [] {
        const float ear[3] = {0, 0, 0};
        const Heard right = heard({5, 0, 0}, ear, 0, 12), left = heard({-5, 0, 0}, ear, 0, 12), far = heard({0, 0, -60}, ear, 0, 12);
        check(right.right > right.left * 2 && left.left > left.right * 2, "lados " + num(right.right) + " " + num(right.left));
        check(heard({5, 0, 0}, ear, 3.14159f, 12).left > right.left * 2, "a camera virou: do outro lado");
        check(far.right < 0.06f && far.dull > 0.4f && far.delay > 0.1f, "longe " + num(far.right));
        check(std::fabs(heard({0, 0, -12}, ear, 0, 12).left - 0.5f) < 0.02f, "metade em 'reach'");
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
