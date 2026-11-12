// Mistura os sons gerados e manda para a caixa de som (miniaudio 0.11.25, dominio publico ou MIT-0).
#include "som.h"
#include "sintese.h"
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_ENGINE
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_GENERATION
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include <map>
#include <mutex>

struct Som::Dados {
    ma_device dispositivo{};
    bool aberto = false;
    std::mutex trava;  // a caixa de som le em outra linha de execucao
    struct Gravado {
        std::vector<float> amostras;
        bool repetir = false;
    };
    std::map<std::string, Gravado> sons;
    struct Voz {
        const Gravado* g;
        size_t pos;
    };
    std::vector<Voz> vozes;
    float geral = 0.6f;

    void misturar(float* saida, ma_uint32 quadros) {
        std::lock_guard<std::mutex> t(trava);
        for (ma_uint32 i = 0; i < quadros; i++) {
            float s = 0;
            for (Voz& v : vozes) {
                if (v.pos >= v.g->amostras.size()) {
                    if (!v.g->repetir) continue;
                    v.pos = 0;
                }
                s += v.g->amostras[v.pos++];
            }
            s *= geral;
            s = s > 1 ? 1 : (s < -1 ? -1 : s);
            saida[2 * i] = saida[2 * i + 1] = s;
        }
        std::erase_if(vozes, [](const Voz& v) { return !v.g->repetir && v.pos >= v.g->amostras.size(); });
    }
    static void chamada(ma_device* d, void* saida, const void*, ma_uint32 quadros) {
        static_cast<Dados*>(d->pUserData)->misturar(static_cast<float*>(saida), quadros);
    }
};

Som::Som() : d(std::make_unique<Dados>()) {}

Som::~Som() {
    if (d->aberto) ma_device_uninit(&d->dispositivo);
}

std::string Som::abrir() {
    ma_device_config c = ma_device_config_init(ma_device_type_playback);
    c.playback.format = ma_format_f32;
    c.playback.channels = 2;
    c.sampleRate = TAXA_SOM;
    c.dataCallback = Dados::chamada;
    c.pUserData = d.get();
    if (ma_device_init(nullptr, &c, &d->dispositivo) != MA_SUCCESS) return "sem caixa de som";
    if (ma_device_start(&d->dispositivo) != MA_SUCCESS) {
        ma_device_uninit(&d->dispositivo);
        return "a caixa de som nao comecou";
    }
    d->aberto = true;
    return "";
}

void Som::receitas(const std::vector<ReceitaSom>& r) {
    std::map<std::string, Dados::Gravado> novos;
    for (const ReceitaSom& x : r) novos[x.nome] = {sintetizar(x), x.repetir};  // gera fora da trava
    std::lock_guard<std::mutex> t(d->trava);
    d->vozes.clear();
    d->sons = std::move(novos);
    for (const auto& [nome, g] : d->sons)
        if (g.repetir) d->vozes.push_back({&g, 0});
}

void Som::tocar(const std::string& nome) {
    std::lock_guard<std::mutex> t(d->trava);
    auto it = d->sons.find(nome);
    if (it != d->sons.end() && d->vozes.size() < 32) d->vozes.push_back({&it->second, 0});
}

void Som::volume_geral(float v) {
    std::lock_guard<std::mutex> t(d->trava);
    d->geral = v;
}
