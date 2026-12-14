// Mistura os sons gerados e manda para a caixa de sound (miniaudio 0.11.25, dominio publico ou MIT-0).
#include "audio.h"
#include "synth.h"
#define MA_NO_DECODING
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
        std::vector<float> samples;
        bool loop = false;
    };
    std::map<std::string, StoredSound> sounds;
    struct Voice {
        const StoredSound* g;
        size_t pos;
        float left = 1, right = 1, dull = 0;
        size_t wait = 0;   // samples until it starts
        float low = 0;     // the low notes, so far
    };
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
                if (v.pos >= v.g->samples.size()) {
                    if (!v.g->loop) continue;
                    v.pos = 0;
                }
                v.low += (1 - v.dull) * (v.g->samples[v.pos++] - v.low);
                l += v.low * v.left, r += v.low * v.right;
            }
            out[2 * i] = std::clamp(l * master, -1.0f, 1.0f), out[2 * i + 1] = std::clamp(r * master, -1.0f, 1.0f);
        }
        std::erase_if(voices, [](const Voice& v) { return !v.g->loop && v.pos >= v.g->samples.size(); });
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

void Audio::recipes(const std::vector<SoundRecipe>& r) {
    std::map<std::string, Impl::StoredSound> incoming;
    for (const SoundRecipe& x : r) incoming[x.name] = {synthesize(x), x.loop};  // gera fora da trava
    std::lock_guard<std::mutex> t(d->mtx);
    d->voices.clear();
    d->sounds = std::move(incoming);
    for (const auto& [name, g] : d->sounds)
        if (g.loop) d->voices.push_back({&g, 0});
}

void Audio::play(const std::string& name, float left, float right, float dull, float delay) {
    std::lock_guard<std::mutex> t(d->mtx);
    auto it = d->sounds.find(name);
    if (it != d->sounds.end() && d->voices.size() < 48) d->voices.push_back({&it->second, 0, left, right, dull, size_t(delay * SAMPLE_RATE)});
}

void Audio::master_volume(float v) {
    std::lock_guard<std::mutex> t(d->mtx);
    d->master = v;
}
