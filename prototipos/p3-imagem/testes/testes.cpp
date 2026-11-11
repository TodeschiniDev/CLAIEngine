// Testes sem tela. Saida curta: "N ok" quando passa; so as falhas quando falha.
// --atualizar-fotos: regrava as fotos de referencia (so quando a mudanca na imagem e de proposito).
// Foto que nao confere: grava a atual e o mapa da diferenca em build/fotos_falhas/ (para o Claude olhar).
#include "shaders.h"
#include "video.h"
#include "vigia.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <stdexcept>
#include <string>

namespace {

int falhas = 0, total = 0;
// Entre sistemas (lavapipe de versoes diferentes) a imagem pode variar um pouco.
// No mesmo sistema ela e identica. Medido e justificado em docs/decisoes/imagem.md.
const int TOLERANCIA_CANAL = 2;
const double TOLERANCIA_PIXELS = 0.005;  // ate 0,5% dos pixels acima da tolerancia de canal

void checar(bool ok, const std::string& o_que) {
    if (!ok) throw std::runtime_error(o_que);
}

void teste(const char* nome, const std::function<void()>& f) {
    total++;
    try {
        f();
    } catch (const std::exception& e) {
        falhas++;
        std::printf("FALHOU %s: %s\n", nome, e.what());
    }
}

std::string erro_de(const std::function<void()>& f) {
    try {
        f();
    } catch (const std::exception& e) {
        return e.what();
    }
    return "(nenhum erro)";
}

const std::string MODELO = CLAI_PASTA_JOGO "/robo.gltf";

Video& video() {
    static Video v(Video::Modo::teste);
    static bool pronto = [] {
        v.carregar_shaders(CLAI_SHADERS_BIN "/cena.vert.spv", CLAI_SHADERS_BIN "/cena.frag.spv");
        v.enviar(carregar_gltf(MODELO));
        return true;
    }();
    (void)pronto;
    return v;
}

Imagem fotografar(float giro) {
    Camera c;
    c.giro = giro;
    return video().foto(160, 160, c);
}

void conferir_foto(const std::string& nome, float giro) {
    Imagem atual = fotografar(giro);
    Imagem ref = ler_png(CLAI_PASTA_FOTOS "/" + nome + ".png");
    checar(!ref.rgba.empty(), "falta a referencia fotos/" + nome + ".png (rode testes --atualizar-fotos)");
    Diferenca d = comparar(atual, ref, TOLERANCIA_CANAL);
    if (d.pixels <= int(TOLERANCIA_PIXELS * ref.largura * ref.altura)) return;
    std::filesystem::create_directories(CLAI_FOTOS_FALHAS);
    salvar_png(CLAI_FOTOS_FALHAS "/" + nome + "_atual.png", atual);
    if (!d.mapa.rgba.empty()) salvar_png(CLAI_FOTOS_FALHAS "/" + nome + "_diferenca.png", d.mapa);
    throw std::runtime_error(std::to_string(d.pixels) + " pixels diferentes (maior diferenca " + std::to_string(d.maior) +
                             "); veja build/fotos_falhas/" + nome + "_*.png");
}

const struct {
    const char* nome;
    float giro;
} FOTOS[] = {{"robo_frente", 0.0f}, {"robo_lado", 1.2f}};

}  // namespace

int main(int argc, char** argv) {
    std::string modo = argc > 1 ? argv[1] : "";
    if (modo == "--atualizar-fotos") {
        std::filesystem::create_directories(CLAI_PASTA_FOTOS);
        for (const auto& f : FOTOS) salvar_png(CLAI_PASTA_FOTOS "/" + std::string(f.nome) + ".png", fotografar(f.giro));
        std::printf("%d fotos de referencia regravadas (placa: %s)\n", int(std::size(FOTOS)), video().placa().c_str());
        return 0;
    }

    if (modo == "--diferencas") {  // informativo: quao longe esta maquina fica das referencias
        for (const auto& f : FOTOS) {
            Diferenca d = comparar(fotografar(f.giro), ler_png(CLAI_PASTA_FOTOS "/" + std::string(f.nome) + ".png"), 0);
            std::printf("%s: %d pixels diferentes, maior diferenca %d\n", f.nome, d.pixels, d.maior);
        }
        return 0;
    }

    teste("robo.gltf carrega", [] {
        Malha m = carregar_gltf(MODELO);
        checar(m.vertices.size() == 192 && m.indices.size() == 288,
               std::to_string(m.vertices.size()) + " vertices, " + std::to_string(m.indices.size()) + " indices");
    });
    teste("glTF com problema explica", [] {
        std::string e = erro_de([] { carregar_gltf("nao_existe.gltf"); });
        checar(e.find("arquivo nao encontrado") != std::string::npos, e);
        std::string ruim = std::string(CLAI_FOTOS_FALHAS) + "/ruim.gltf";
        std::filesystem::create_directories(CLAI_FOTOS_FALHAS);
        std::ofstream(ruim) << "{ isto nao e json";
        e = erro_de([&] { carregar_gltf(ruim); });
        checar(e.find("nao e um glTF valido") != std::string::npos, e);
    });
    teste("fotos de teste usam a placa simulada", [] {
        checar(video().placa().find("llvmpipe") != std::string::npos, video().placa());
    });
    teste("mesma foto duas vezes e identica", [] {
        checar(impressao(fotografar(0.7f)) == impressao(fotografar(0.7f)), "fotos diferentes");
    });
    for (const auto& f : FOTOS)
        teste((std::string("foto confere: ") + f.nome).c_str(), [&] { conferir_foto(f.nome, f.giro); });
    teste("comparacao percebe mudanca no modelo", [] {
        Imagem antes = fotografar(0);
        Malha m = carregar_gltf(MODELO);
        for (Vertice& v : m.vertices)
            if (v.cor[2] > 0.9f) v.cor[0] = 1, v.cor[1] = 0, v.cor[2] = 0;  // olhos azuis viram vermelhos
        video().enviar(m);
        Diferenca d = comparar(fotografar(0), antes, TOLERANCIA_CANAL);
        video().enviar(carregar_gltf(MODELO));
        checar(d.pixels > 10 && d.pixels < 200, std::to_string(d.pixels) + " pixels mudaram");
    });
    teste("shader com erro explica a linha", [] {
        std::string fonte = std::string(CLAI_FOTOS_FALHAS) + "/ruim.frag";
        std::ofstream(fonte) << "#version 450\nvoid main() { x = 1; }\n";
        std::string e = compilar_shader(fonte, fonte + ".spv");
        checar(e.find("ERROR") != std::string::npos && e.find(":2:") != std::string::npos, e);
    });
    teste("vigia percebe arquivo alterado", [] {
        std::string c = std::string(CLAI_FOTOS_FALHAS) + "/vigiado.txt";
        std::ofstream(c) << "a";
        Vigia v;
        v.vigiar(c);
        checar(v.mudados().empty(), "acusou mudanca sem mudar");
        std::filesystem::last_write_time(c, std::filesystem::last_write_time(c) + std::chrono::seconds(2));
        checar(v.mudados().size() == 1, "nao percebeu a mudanca");
        checar(v.mudados().empty(), "acusou duas vezes");
    });

    if (falhas) std::printf("%d de %d falharam\n", falhas, total);
    else std::printf("%d ok\n", total);
    return falhas ? 1 : 0;
}
