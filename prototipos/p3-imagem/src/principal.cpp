// Visualizador do protototipo 3. Uso:
//   jogo.exe                     janela com o robo girando (placa de verdade); recarrega robo.gltf e
//                                os shaders quando mudam no disco; F12 salva foto; Esc fecha.
//   jogo.exe --foto saida.png [giro]   foto de teste (placa simulada) e sai.
#include "shaders.h"
#include "video.h"
#include "vigia.h"
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <string>

namespace {

const std::string MODELO = CLAI_PASTA_JOGO "/robo.gltf";
const std::string VERT = CLAI_SHADERS "/cena.vert", FRAG = CLAI_SHADERS "/cena.frag";
const std::string VERT_SPV = CLAI_SHADERS_BIN "/cena.vert.spv", FRAG_SPV = CLAI_SHADERS_BIN "/cena.frag.spv";

int foto_de_teste(const std::string& saida, float giro) {
    Video v(Video::Modo::teste);
    v.carregar_shaders(VERT_SPV, FRAG_SPV);
    v.enviar(carregar_gltf(MODELO));
    Camera c;
    c.giro = giro;
    if (!salvar_png(saida, v.foto(160, 160, c))) throw std::runtime_error("nao consegui gravar " + saida);
    std::printf("foto salva: %s\n", saida.c_str());
    return 0;
}

// Recarrega o que mudou; erro no arquivo novo mantem o antigo e avisa.
void recarregar(Video& v, Vigia& vigia) {
    for (const std::string& c : vigia.mudados()) {
        try {
            if (c == MODELO) {
                v.enviar(carregar_gltf(MODELO));
                std::printf("recarregou robo.gltf\n");
            } else {
                std::string erro = compilar_shader(VERT, VERT_SPV);
                if (erro.empty()) erro = compilar_shader(FRAG, FRAG_SPV);
                if (!erro.empty()) throw std::runtime_error(erro);
                v.carregar_shaders(VERT_SPV, FRAG_SPV);
                std::printf("recarregou shaders\n");
            }
        } catch (const std::exception& e) {
            std::printf("erro ao recarregar (mantido o anterior): %s\n", e.what());
        }
        std::fflush(stdout);
    }
}

int janela() {
    Video v(Video::Modo::janela);
    v.carregar_shaders(VERT_SPV, FRAG_SPV);
    v.enviar(carregar_gltf(MODELO));
    v.abrir_janela(800, 600, "CLAIEngine - prototipo 3");
    std::printf("janela aberta (placa: %s). F12 salva foto, Esc fecha.\n", v.placa().c_str());
    std::fflush(stdout);
    Vigia vigia;
    for (const std::string& c : {MODELO, VERT, FRAG}) vigia.vigiar(c);
    using Relogio = std::chrono::steady_clock;
    auto inicio = Relogio::now(), ultima_vigia = inicio;
    Camera c;
    int fotos = 0;
    for (;;) {
        auto agora = Relogio::now();
        c.giro = std::chrono::duration<float>(agora - inicio).count() * 0.6f;
        if (!v.quadro(c)) return 0;
        if (agora - ultima_vigia > std::chrono::milliseconds(500)) {
            recarregar(v, vigia);
            ultima_vigia = agora;
        }
        if (v.tecla_foto()) {
            std::string nome = "foto_" + std::to_string(++fotos) + ".png";
            salvar_png(nome, v.foto(640, 480, c));
            std::printf("foto salva: %s\n", nome.c_str());
            std::fflush(stdout);
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    try {
        std::string modo = argc > 1 ? argv[1] : "";
        if (modo == "--foto") return foto_de_teste(argc > 2 ? argv[2] : "foto.png", argc > 3 ? std::stof(argv[3]) : 0);
        return janela();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "erro: %s\n", e.what());
        return 1;
    }
}
