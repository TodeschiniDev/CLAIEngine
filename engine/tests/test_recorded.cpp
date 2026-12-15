// Recorded sounds (files, a folder of takes, made-up stand-in) and what muffles them; what feet walk on.
#include "support.h"
#include "audio.h"
#include "hearing.h"
#include "synth.h"
#include "takes.h"
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>

namespace {

// A wav of 'seconds' of a note at 'rate' samples per second (16 bits, mono).
void write_wav(const std::string& path, double seconds, int rate, double freq) {
    const uint32_t n = uint32_t(seconds * rate), bytes = n * 2;
    std::ofstream f(path, std::ios::binary);
    auto u32 = [&](uint32_t v) { f.write(reinterpret_cast<const char*>(&v), 4); };
    auto u16 = [&](uint16_t v) { f.write(reinterpret_cast<const char*>(&v), 2); };
    f.write("RIFF", 4), u32(36 + bytes), f.write("WAVEfmt ", 8), u32(16), u16(1), u16(1), u32(uint32_t(rate)), u32(uint32_t(rate) * 2), u16(2), u16(16);
    f.write("data", 4), u32(bytes);
    for (uint32_t i = 0; i < n; i++) u16(uint16_t(int16_t(16000 * std::sin(6.2831853 * freq * i / rate))));
}

}  // namespace

void tests_recorded() {
    test("som gravado: arquivo lido em 48 mil por segundo; pasta = varias versoes; sem arquivo, o inventado", [] {
        namespace fs = std::filesystem;
        const std::string dir = (fs::temp_directory_path() / "claie_sons").string();
        fs::remove_all(dir), fs::create_directories(dir + "/passos");
        write_wav(dir + "/passos/a.wav", 0.5, 44100, 300), write_wav(dir + "/passos/b.wav", 0.25, 44100, 300);
        const std::vector<float> one = read_sound_file(dir + "/passos/a.wav");
        check(std::abs(int(one.size()) - SAMPLE_RATE / 2) < 50, "tamanho " + num(one.size()));
        check(std::abs(rms(one) - 0.345) < 0.03, "volume " + num(rms(one)));
        std::map<std::string, std::vector<float>> seen;
        const SoundReader read = [&](const std::string& p) -> const std::vector<float>& { return seen[p] = read_sound_file(p); };
        SoundRecipe r;
        r.name = "passo", r.file = "passos", r.volume = 0.5;
        std::string problems;
        auto takes = make_takes(r, dir, read, problems);
        check(takes.size() == 2 && problems.empty(), num(takes.size()) + " versoes; " + problems);
        check(std::abs(rms(takes[0]) - 0.345 * 0.5) < 0.03, "volume da receita");
        r.file = "nada";
        SoundRecipe stand_in;
        stand_in.duration = 0.2, r.parts = {stand_in};
        takes = make_takes(r, dir, read, problems);
        check(takes.size() == 1 && rms(takes[0]) > 0.005 && problems.find("nada") != std::string::npos, "inventado no lugar: " + num(takes.size()) + " " + num(takes.empty() ? 0 : rms(takes[0])) + " " + problems);
        SoundRecipe mix;  // a recorded part inside a made-up sound, later
        mix.name = "recarga", mix.volume = 1, mix.parts = {stand_in};
        mix.parts.push_back(SoundRecipe{}), mix.parts[1].file = "passos/b.wav", mix.parts[1].at = 1, mix.parts[1].volume = 1;
        problems.clear();
        takes = make_takes(mix, dir, read, problems);
        check(takes.size() == 1 && takes[0].size() >= size_t(SAMPLE_RATE * 1.24) && problems.empty(), "parte gravada: " + num(takes[0].size()));
        fs::remove_all(dir);
    });
    test("paredes entre o som e quem ouve; o chao sob os pes", [] {
        Game j;
        j.scripts.run_text("ground {}\narchetype { name = 'slab', visual = 'n.glb' }\n"
                           "box { name = 'floor', x = 20, y = 0.1, z = 0, size = 1, fixed = true, archetype = 'slab' }\n"
                           "sphere { name = 'a', x = 20, y = 1.5, z = 0, radius = 0.4 }\n"
                           "sphere { name = 'b', x = -20, y = 0.4, z = 0, radius = 0.4 }", "f.lua", j.world);
        for (double z : {5.0, 9.0}) {  // walls 20 cm thick
            Object o;
            o.name = z < 7 ? "wall" : "wall2", o.shape = ShapeKind::box, o.movable = false;
            o.half_x = 3, o.half_height = 1.5, o.half_z = 0.1, o.origin = {0, 1.5, z};
            add_object(j.world, o);
        }
        j.world.loading = false;
        check(walls_between(j.world, {0, 1.5, 0}, {0, 1.5, 3}) == 0, "sem parede");
        check(walls_between(j.world, {0, 1.5, 0}, {0, 1.5, 7}) == 1, "uma parede: " + num(walls_between(j.world, {0, 1.5, 0}, {0, 1.5, 7})));
        check(walls_between(j.world, {0, 1.5, 0}, {0, 1.5, 12}) == 2, "duas paredes");
        check(walls_between(j.world, {0, 1.5, 0}, {0, 1.5, 4.8}) == 0, "som encostado na parede conta como de fora");
        for (int i = 0; i < 60; i++) step_once(j);
        check(ground_under(j.world, *find_object(j.world, "a")) == "slab", "na peca: " + ground_under(j.world, *find_object(j.world, "a")));
        check(ground_under(j.world, *find_object(j.world, "b")) == "terrain" || ground_under(j.world, *find_object(j.world, "b")) == "ground",
              "no chao: " + ground_under(j.world, *find_object(j.world, "b")));
    });
}
