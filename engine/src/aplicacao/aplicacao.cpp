#include "aplicacao.h"
#include "cena.h"
#include "conversa.h"
#include "som.h"
#include "vigia.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <stdexcept>

namespace {

const std::string VERT_SPV = CLAI_SHADERS_BIN "/cena.vert.spv", FRAG_SPV = CLAI_SHADERS_BIN "/cena.frag.spv";

MalhasDaCena preparar(Video& v) {
    v.carregar_shaders(VERT_SPV, FRAG_SPV);
    v.carregar_tela(CLAI_SHADERS_BIN "/tela.vert.spv", CLAI_SHADERS_BIN "/tela.frag.spv", CLAI_FONTE);
    MalhasDaCena m;
    m.cubo = v.enviar(cubo());
    m.esfera = v.enviar(esfera());
    return m;
}

void avisar(const std::string& texto) {
    std::printf("%s\n", texto.c_str());
    std::fflush(stdout);
}

int foto_de_teste(const ConfigJogo& cfg, const std::string& saida, long passos) {
    Video v(Video::Modo::teste);
    MalhasDaCena malhas = preparar(v);
    std::string erro;
    auto j = nova_partida(cfg.pasta, erro);
    if (!j) throw std::runtime_error(erro);
    for (long i = 0; i < passos; i++) avancar_um(*j);
    if (!salvar_png(saida, v.foto(320, 200, Vista{}, montar_cena(j->mundo, malhas), montar_luz(j->mundo),
                                  montar_tela(j->mundo, 320, 200))))
        throw std::runtime_error("nao consegui gravar " + saida);
    avisar("foto salva: " + saida + " (passo " + std::to_string(passos) + ")");
    return 0;
}

int janela(const ConfigJogo& cfg) {
    Video v(Video::Modo::janela);
    MalhasDaCena malhas = preparar(v);
    std::string erro;
    auto j = nova_partida(cfg.pasta, erro);
    if (!j) throw std::runtime_error(erro);
    Conversa conversa(cfg.porta);
    Som som;
    if (std::string e = som.abrir(); !e.empty()) avisar("som desligado: " + e);
    som.receitas(j->mundo.receitas_som);
    v.abrir_janela(1024, 640, cfg.titulo);
    avisar("janela aberta (placa: " + v.placa() + "). Jogador 1: WASD e Espaco. Jogador 2: controle "
           "(alavanca e A) ou setas e Enter. Q/E gira, roda aproxima, P pausa, R recomeca, F12 foto, Esc fecha.");
    const std::string fotos_dir = cfg.pasta + "/../fotos_tiradas";
    Vigia vigia;
    for (const char* a : {"/fase.lua", "/comportamentos.lua"}) vigia.vigiar(cfg.pasta + a);
    Vista vista;
    bool andando[2] = {false, false};
    int fotos = 0;
    using Relogio = std::chrono::steady_clock;
    auto ultimo = Relogio::now(), ultima_vigia = ultimo;
    double acumulado = 0;

    auto recomecar = [&](const char* motivo) {
        std::string e;
        auto nova = nova_partida(cfg.pasta, e);
        if (!nova) return avisar("erro na fase (mantida a anterior): " + e);
        j = std::move(nova);
        som.receitas(j->mundo.receitas_som);
        avisar(std::string(motivo) + ": fase recomecada");
    };
    auto tirar_foto = [&](const std::string& nome) {
        std::filesystem::create_directories(fotos_dir);
        std::string caminho = fotos_dir + "/" + nome + ".png";
        salvar_png(caminho, v.foto(640, 400, vista, montar_cena(j->mundo, malhas), montar_luz(j->mundo),
                                    montar_tela(j->mundo, 640, 400)));
        return caminho;
    };

    for (;;) {
        Controles c = v.controles();
        if (c.fechar) return 0;
        auto agora = Relogio::now();
        double dt = std::chrono::duration<double>(agora - ultimo).count();
        ultimo = agora;
        if (!c.aviso.empty()) std::printf("%s", c.aviso.c_str()), std::fflush(stdout);
        vista.giro += float(dt) * 1.5f * (float(c.girar_dir) - float(c.girar_esq) + c.girar);
        vista.distancia = std::fmax(3.0f, std::fmin(80.0f, vista.distancia * std::pow(0.9f, c.roda)));
        if (c.pausar) j->pausado = !j->pausado, avisar(j->pausado ? "pausado" : "rodando");
        if (c.recomecar) recomecar("R");
        if (c.foto) avisar("foto salva: " + tirar_foto("foto_" + std::to_string(++fotos)));

        std::string comandos[2] = {comando_do_jogador(c.jogador[0], vista, andando[0]),
                                   comando_do_jogador(c.jogador[1], vista, andando[1])};
        acumulado = std::fmin(acumulado + dt, 0.25);  // nao tenta recuperar travadas longas
        while (acumulado >= PASSO_SEGUNDOS) {
            acumulado -= PASSO_SEGUNDOS;
            if (j->pausado) continue;
            for (int k = 0; k < 2; k++) {
                if (comandos[k].empty()) continue;
                j->fila.push_back({0, k + 1, comandos[k]});
                if (c.jogador[k].pular || c.jogador[k].acao) comandos[k].clear();  // vale um passo so
            }
            try {
                avancar_um(*j);
            } catch (const std::exception& e) {
                j->pausado = true;
                avisar(std::string("erro no script, jogo pausado: ") + e.what());
            }
        }
        for (const std::string& s : j->mundo.sons_pendentes) som.tocar(s);
        j->mundo.sons_pendentes.clear();
        conversa.atender(0, [&](const std::string& linha) {
            if (linha.rfind("foto", 0) == 0) {
                std::string nome = linha.size() > 5 ? linha.substr(5) : "conversa";
                for (char ch : nome)
                    if (!isalnum((unsigned char)ch) && ch != '_' && ch != '-')
                        return std::string("erro: nome so com letras, numeros, _ e -");
                return "foto salva: " + tirar_foto(nome);
            }
            return responder(*j, linha);
        });
        if (j->encerrar) return 0;
        if (agora - ultima_vigia > std::chrono::milliseconds(500)) {
            if (!vigia.mudados().empty()) recomecar("arquivo da fase mudou");
            ultima_vigia = agora;
        }
        int jl = 0, ja = 0;
        v.tamanho_janela(jl, ja);
        v.quadro(vista, montar_cena(j->mundo, malhas), montar_luz(j->mundo), montar_tela(j->mundo, jl, ja));
    }
}

}  // namespace

int executar(const ConfigJogo& cfg, int argc, char** argv) {
    try {
        std::string modo = argc > 1 ? argv[1] : "";
        if (modo == "--foto")
            return foto_de_teste(cfg, argc > 2 ? argv[2] : "foto.png", argc > 3 ? std::stol(argv[3]) : 0);
        return janela(cfg);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "erro: %s\n", e.what());
        return 1;
    }
}
