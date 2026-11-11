// Testes sem tela. Saida curta: "N ok" quando passa; so as falhas quando falha.
// --atualizar-fotos: regrava as fotos de referencia (so quando a mudanca na imagem e de proposito).
// --diferencas: quao longe esta maquina fica das referencias (informativo).
#include "cena.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <stdexcept>
#include <string>

namespace {

int falhas = 0, total = 0;
const int TOLERANCIA_CANAL = 2;          // mesma margem do prototipo 3 (medido: 0)
const double TOLERANCIA_PIXELS = 0.005;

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

std::unique_ptr<Jogo> partida() {
    std::string erro;
    auto j = nova_partida(CLAI_PASTA_JOGO, erro);
    checar(j != nullptr, erro);
    return j;
}

struct Camara {
    Video video{Video::Modo::teste};
    MalhasDaCena malhas;
    Camara() {
        video.carregar_shaders(CLAI_SHADERS_BIN "/cena.vert.spv", CLAI_SHADERS_BIN "/cena.frag.spv");
        malhas.cubo = video.enviar(cubo());
        malhas.esfera = video.enviar(esfera());
    }
};
Camara& camara() {
    static Camara c;
    return c;
}

Imagem foto_no_passo(long passos) {
    auto j = partida();
    for (long i = 0; i < passos; i++) avancar_um(*j);
    return camara().video.foto(320, 200, Vista{}, montar_cena(j->mundo, camara().malhas));
}

const struct {
    const char* nome;
    long passo;
} FOTOS[] = {{"fase_inicio", 0}, {"fase_passo_300", 300}};

void conferir_foto(const std::string& nome, long passo) {
    Imagem atual = foto_no_passo(passo);
    Imagem ref = ler_png(CLAI_PASTA_FOTOS "/" + nome + ".png");
    checar(!ref.rgba.empty(), "falta a referencia fotos/" + nome + ".png (rode testes --atualizar-fotos)");
    Diferenca d = comparar(atual, ref, TOLERANCIA_CANAL);
    if (d.pixels <= int(TOLERANCIA_PIXELS * ref.largura * ref.altura)) return;
    std::filesystem::create_directories(CLAI_FOTOS_FALHAS);
    salvar_png(CLAI_FOTOS_FALHAS "/" + nome + "_atual.png", atual);
    if (!d.mapa.rgba.empty()) salvar_png(CLAI_FOTOS_FALHAS "/" + nome + "_diferenca.png", d.mapa);
    throw std::runtime_error(std::to_string(d.pixels) + " pixels diferentes; veja build/fotos_falhas/" + nome + "_*.png");
}

}  // namespace

int main(int argc, char** argv) {
    std::string modo = argc > 1 ? argv[1] : "";
    if (modo == "--atualizar-fotos" || modo == "--diferencas") {
        std::filesystem::create_directories(CLAI_PASTA_FOTOS);
        for (const auto& f : FOTOS) {
            std::string c = CLAI_PASTA_FOTOS "/" + std::string(f.nome) + ".png";
            if (modo == "--atualizar-fotos") {
                salvar_png(c, foto_no_passo(f.passo));
                continue;
            }
            Diferenca d = comparar(foto_no_passo(f.passo), ler_png(c), 0);
            std::printf("%s: %d pixels diferentes, maior diferenca %d\n", f.nome, d.pixels, d.maior);
        }
        if (modo == "--atualizar-fotos") std::printf("%d fotos de referencia regravadas\n", int(std::size(FOTOS)));
        return 0;
    }

    teste("fase carrega com o chao como objeto", [] {
        auto j = partida();
        checar(j->mundo.estado.objetos.size() == 60 && j->mundo.estado.objetos[0].nome == "chao",
               std::to_string(j->mundo.estado.objetos.size()) + " objetos");
    });
    teste("cena tem um desenho por objeto, com forma e cor", [] {
        auto j = partida();
        auto cena = montar_cena(j->mundo, {7, 9});
        checar(cena.size() == 60, "desenhos: " + std::to_string(cena.size()));
        checar(cena[0].malha == 7 && cena.back().malha == 9 && cena.back().cor[2] == 1.0f, "chao ou heroi errado");
    });
    teste("cor errada na fase explica", [] {
        Jogo j;
        try {
            j.scripts.rodar_texto("caixa { nome = 'a', cor = { 1, 'x', 0 } }", "f.lua", j.mundo);
            checar(false, "nao deu erro");
        } catch (const std::exception& e) {
            checar(std::string(e.what()).find("cor e uma lista de 3 numeros") != std::string::npos, e.what());
        }
    });
    teste("fase com erro mantem explicacao e nao cria partida", [] {
        std::string pasta = std::string(CLAI_FOTOS_FALHAS) + "/fase_ruim";
        std::filesystem::create_directories(pasta);
        std::ofstream(pasta + "/comportamentos.lua") << "";
        std::ofstream(pasta + "/fase.lua") << "caixa { y = 1 }";
        std::string erro;
        checar(nova_partida(pasta, erro) == nullptr && erro.find("objeto sem nome") != std::string::npos, erro);
    });
    teste("teclas viram comando relativo a camera", [] {
        Vista v;
        v.giro = 0;
        bool andando = false;
        Controles c;
        c.frente = true;
        checar(comando_do_jogador(c, v, andando) == "mover 0.000 -1.000", comando_do_jogador(c, v, andando));
        c.frente = false;
        checar(comando_do_jogador(c, v, andando) == "mover 0 0", "soltar a tecla para o heroi");
        checar(comando_do_jogador(c, v, andando).empty(), "parado nao manda nada");
        c.pular = c.direita = true;
        checar(comando_do_jogador(c, v, andando) == "pular", "pular tem prioridade");
    });
    teste("heroi anda na velocidade certa e para", [] {
        auto j = partida();
        for (int i = 0; i < 30; i++) j->fila.push_back({0, 1, "mover 1 0"}), avancar_um(*j);
        uint32_t c = achar(j->mundo, "heroi")->corpo;
        checar(std::abs(j->mundo.fisica.velocidade(c).x - 3) < 0.2, "vx " + std::to_string(j->mundo.fisica.velocidade(c).x));
        j->fila.push_back({0, 1, "mover 0 0"});
        avancar_um(*j);
        checar(std::abs(j->mundo.fisica.velocidade(c).x) < 0.2, "nao parou");
    });
    for (const auto& f : FOTOS)
        teste((std::string("foto confere: ") + f.nome).c_str(), [&] { conferir_foto(f.nome, f.passo); });

    if (falhas) std::printf("%d de %d falharam\n", falhas, total);
    else std::printf("%d ok\n", total);
    return falhas ? 1 : 0;
}
