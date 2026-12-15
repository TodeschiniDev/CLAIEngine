// Mixes the sounds and sends them to the speakers; reads sound files (miniaudio 0.11.25, public domain or MIT-0).
#include "audio.h"
#include "synth.h"
#include "takes.h"
#define MA_NO_ENCODING
#define MA_NO_ENGINE
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_GENERATION
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include <algorithm>
#include <map>
#include <mutex>

struct Audio::Impl {
    ma_device device{};
    bool is_open = false;
    std::mutex mtx;  // a caixa de som le em outra linha de execucao
    struct StoredSound {
        std::vector<std::vector<float>> takes;  // a recorded sound: one per file
        bool loop = false;
        double vary = 0;
        size_t last = 0;  // the take played last (the next one is another)
    };
    std::map<std::string, StoredSound> sounds;
    std::map<std::string, std::vector<float>> files;  // read once, kept for the next match
    uint32_t luck = 12345;  // which take, how high: only the speakers hear it
    struct Voice {
        const std::vector<float>* g;
        double pos = 0;
        float left = 1, right = 1, dull = 0;
        size_t wait = 0;   // samples until it starts
        float low = 0;     // the low notes, so far
        bool loop = false;
        double rate = 1;   // a little higher or lower
    };
    float chance() { return luck = luck * 1664525u + 1013904223u, float(luck >> 8) / float(1u << 24); }
    std::vector<Voice> voices;
    float master = 0.6f;

    void mix_audio(float* out, ma_uint32 frames) {
        std::lock_guard<std::mutex> t(mtx);
        for (ma_uint32 i = 0; i < frames; i++) {
            float l = 0, r = 0;
            for (Voice& v : voices) {
                if (v.wait > 0) {
                    v.wait--;
                    continue;
                }
                const std::vector<float>& a = *v.g;
                if (v.pos + 1 >= double(a.size())) {
                    if (!v.loop || a.size() < 2) continue;
                    v.pos = 0;
                }
                const size_t k = size_t(v.pos);
                const float t = float(v.pos - double(k)), x = a[k] + (a[k + 1] - a[k]) * t;
                v.pos += v.rate;
                v.low += (1 - v.dull) * (x - v.low);
                l += v.low * v.left, r += v.low * v.right;
            }
            out[2 * i] = std::clamp(l * master, -1.0f, 1.0f), out[2 * i + 1] = std::clamp(r * master, -1.0f, 1.0f);
        }
        std::erase_if(voices, [](const Voice& v) { return !v.loop && v.pos + 1 >= double(v.g->size()); });
    }
    static void callback(ma_device* d, void* out, const void*, ma_uint32 frames) {
        static_cast<Impl*>(d->pUserData)->mix_audio(static_cast<float*>(out), frames);
    }
};

Audio::Audio() : d(std::make_unique<Impl>()) {}

Audio::~Audio() {
    if (d->is_open) ma_device_uninit(&d->device);
}

std::string Audio::open() {
    ma_device_config c = ma_device_config_init(ma_device_type_playback);
    c.playback.format = ma_format_f32;
    c.playback.channels = 2;
    c.sampleRate = SAMPLE_RATE;
    c.dataCallback = Impl::callback;
    c.pUserData = d.get();
    if (ma_device_init(nullptr, &c, &d->device) != MA_SUCCESS) return "sem caixa de som";
    if (ma_device_start(&d->device) != MA_SUCCESS) {
        ma_device_uninit(&d->device);
        return "a caixa de som nao comecou";
    }
    d->is_open = true;
    return "";
}

std::vector<float> read_sound_file(const std::string& path) {
    ma_decoder_config c = ma_decoder_config_init(ma_format_f32, 1, SAMPLE_RATE);
    ma_decoder dec;
    if (ma_decoder_init_file(path.c_str(), &c, &dec) != MA_SUCCESS) return {};
    std::vector<float> all;
    float chunk[4096];
    ma_uint64 got = 0;
    while (ma_decoder_read_pcm_frames(&dec, chunk, 4096, &got) == MA_SUCCESS && got > 0) all.insert(all.end(), chunk, chunk + got);
    ma_decoder_uninit(&dec);
    return all;
}

std::string Audio::recipes(const std::vector<SoundRecipe>& r, const std::string& assets) {
    std::map<std::string, Impl::StoredSound> incoming;
    std::string problems;
    const SoundReader read = [&](const std::string& path) -> const std::vector<float>& {
        auto it = d->files.find(path);
        if (it == d->files.end()) it = d->files.emplace(path, read_sound_file(path)).first;
        return it->second;
    };
    for (const SoundRecipe& x : r) incoming[x.name] = {make_takes(x, assets, read, problems), x.loop, x.vary};  // outside the lock
    std::lock_guard<std::mutex> t(d->mtx);
    d->voices.clear();
    d->sounds = std::move(incoming);
    for (const auto& [name, g] : d->sounds)
        if (g.loop && !g.takes.empty()) d->voices.push_back({&g.takes[0], 0, 1, 1, 0, 0, 0, true});
    return problems;
}

void Audio::play(const std::string& name, float left, float right, float dull, float delay) {
    std::lock_guard<std::mutex> t(d->mtx);
    auto it = d->sounds.find(name);
    if (it == d->sounds.end() || it->second.takes.empty() || d->voices.size() >= 48) return;
    Impl::StoredSound& g = it->second;
    size_t k = g.takes.size() > 1 ? size_t(d->chance() * float(g.takes.size() - 1)) : 0;
    if (g.takes.size() > 1 && k >= g.last) k++;  // never the same twice in a row
    g.last = k;
    const double rate = 1 + g.vary * (2 * d->chance() - 1);
    d->voices.push_back({&g.takes[k], 0, left, right, dull, size_t(delay * SAMPLE_RATE), 0, false, rate});
}

