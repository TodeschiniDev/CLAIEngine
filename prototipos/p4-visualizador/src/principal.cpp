// Visualizador de fases (prototipo 4). Uso:
//   jogo.exe                      janela: fase rodando na fisica, heroi no WASD/Espaco, camera Q/E e roda,
//                                 P pausa, R recomeca, F12 foto, Esc fecha. Recarrega a fase quando os
//                                 arquivos mudam. Conversa com o Claude na porta 7777 (mais o comando foto).
//   jogo.exe --foto saida.png N   foto de teste (placa simulada) da fase no passo N e sai.
#include "cena.h"
#include "conversa.h"
#include "vigia.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <stdexcept>

namespace {

const std::string PASTA = CLAI_PASTA_JOGO;
const std::string VERT_SPV = CLAI_SHADERS_BIN "/cena.vert.spv", FRAG_SPV = CLAI_SHADERS_BIN "/cena.frag.spv";

MalhasDaCena preparar(Video& v) {
    v.carregar_shaders(VERT_SPV, FRAG_SPV);
    MalhasDaCena m;
    m.cubo = v.enviar(cubo());
    m.esfera = v.enviar(esfera());
    return m;
}

int foto_de_teste(const std::string& saida, long passos) {
    Video v(Video::Modo::teste);
    MalhasDaCena malhas = preparar(v);
    std::string erro;
    auto j = nova_partida(PASTA, erro);
    if (!j) throw std::runtime_error(erro);
    for (long i = 0; i < passos; i++) avancar_um(*j);
    if (!salvar_png(saida, v.foto(320, 200, Vista{}, montar_cena(j->mundo, malhas))))
        throw std::runtime_error("nao consegui gravar " + saida);
    std::printf("foto salva: %s (passo %ld)\n", saida.c_str(), passos);
    return 0;
}

void avisar(const std::string& texto) {
    std::printf("%s\n", texto.c_str());
    std::fflush(stdout);
}

int janela() {
    Video v(Video::Modo::janela);
    MalhasDaCena malhas = preparar(v);
    std::string erro;
    auto j = nova_partida(PASTA, erro);
    if (!j) throw std::runtime_error(erro);
    Conversa conversa(7777);
    v.abrir_janela(1024, 640, "CLAIEngine - visualizador de fases");
    avisar("janela aberta (placa: " + v.placa() + "). WASD anda, Espaco pula, Q/E gira, roda aproxima, "
           "P pausa, R recomeca, F12 foto, Esc fecha.");
    Vigia vigia;
    for (const char* a : {"/fase.lua", "/comportamentos.lua"}) vigia.vigiar(PASTA + a);
    Vista vista;
    bool andando = false;
    int fotos = 0;
    using Relogio = std::chrono::steady_clock;
    auto ultimo = Relogio::now(), ultima_vigia = ultimo;
    double acumulado = 0;

    auto recomecar = [&](const char* motivo) {
        std::string e;
        auto nova = nova_partida(PASTA, e);
        if (!nova) return avisar("erro na fase (mantida a anterior): " + e);
        j = std::move(nova);
        avisar(std::string(motivo) + ": fase recomecada");
    };
    auto tirar_foto = [&](const std::string& nome) {
        std::filesystem::create_directories(CLAI_PASTA_FOTOS_TIRADAS);
        std::string caminho = CLAI_PASTA_FOTOS_TIRADAS "/" + nome + ".png";
        salvar_png(caminho, v.foto(640, 400, vista, montar_cena(j->mundo, malhas)));
        return caminho;
    };

    for (;;) {
        Controles c = v.controles();
        if (c.fechar) return 0;
        auto agora = Relogio::now();
        double dt = std::chrono::duration<double>(agora - ultimo).count();
        ultimo = agora;
        vista.giro += float(dt) * 1.5f * (float(c.girar_dir) - float(c.girar_esq));
        vista.distancia = std::fmax(3.0f, std::fmin(80.0f, vista.distancia * std::pow(0.9f, c.roda)));
        if (c.pausar) j->pausado = !j->pausado, avisar(j->pausado ? "pausado" : "rodando");
        if (c.recomecar) recomecar("R");
        if (c.foto) avisar("foto salva: " + tirar_foto("foto_" + std::to_string(++fotos)));

        std::string comando = comando_do_jogador(c, vista, andando);
        acumulado = std::fmin(acumulado + dt, 0.25);  // nao tenta recuperar travadas longas
        while (acumulado >= PASSO_SEGUNDOS) {
            acumulado -= PASSO_SEGUNDOS;
            if (j->pausado) continue;
            if (!comando.empty()) j->fila.push_back({0, 1, comando}), comando = c.pular ? "" : comando;
            try {
                avancar_um(*j);
            } catch (const std::exception& e) {
                j->pausado = true;
                avisar(std::string("erro no script, jogo pausado: ") + e.what());
            }
        }
        conversa.atender(0, [&](const std::string& linha) {
            if (linha.rfind("foto", 0) == 0) {
                std::string nome = linha.size() > 5 ? linha.substr(5) : "conversa";
                for (char ch : nome)
                    if (!isalnum((unsigned char)ch) && ch != '_' && ch != '-') return std::string("erro: nome so com letras, numeros, _ e -");
                return "foto salva: " + tirar_foto(nome);
            }
            return responder(*j, linha);
        });
        if (j->encerrar) return 0;
        if (agora - ultima_vigia > std::chrono::milliseconds(500)) {
            if (!vigia.mudados().empty()) recomecar("arquivo da fase mudou");
            ultima_vigia = agora;
        }
        v.quadro(vista, montar_cena(j->mundo, malhas));
    }
}

}  // namespace

int main(int argc, char** argv) {
    try {
        std::string modo = argc > 1 ? argv[1] : "";
        if (modo == "--foto") return foto_de_teste(argc > 2 ? argv[2] : "foto.png", argc > 3 ? std::stol(argv[3]) : 0);
        return janela();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "erro: %s\n", e.what());
        return 1;
    }
}
