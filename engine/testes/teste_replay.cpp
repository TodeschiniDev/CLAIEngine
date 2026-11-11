// Testes de entradas, registros e replay.
#include "apoio.h"
#include <filesystem>
#include <fstream>
#include <iterator>

void testes_replay() {
    teste("entrada vale no passo seguinte e vira registro", [] {
        Jogo j;
        carregar_padrao(j);
        responder(j, "passo 30");
        checar(contem(responder(j, "entrada 1 pular"), "vale no passo 30"), "fila");
        double antes = j.mundo.fisica.posicao(achar(j.mundo, "heroi")->corpo).y;
        responder(j, "passo 10");
        checar(j.mundo.fisica.posicao(achar(j.mundo, "heroi")->corpo).y > antes + 0.3, "heroi nao subiu");
        responder(j, "entrada 1 voar");
        responder(j, "passo");
        std::string r = responder(j, "registros 2");
        checar(contem(r, "[30] heroi pulou") && contem(r, "[40] comando desconhecido para o heroi: 'voar'"), r);
    });
    teste("entrada errada explica o formato", [] {
        Jogo j;
        checar(contem(responder(j, "entrada 9 pular"), "jogador 1 a 8"), "jogador 9");
        checar(contem(responder(j, "entrada 1"), "falta o comando"), "sem comando");
    });
    auto partida = [](Jogo& j) {
        carregar_padrao(j);
        responder(j, "passo 50");
        responder(j, "entrada 1 mover 1 0");
        responder(j, "passo 70");
        responder(j, "entrada 1 pular");
        responder(j, "passo 200");
    };
    teste("replay da partida confere", [&] {
        Jogo j;
        partida(j);
        std::string r = verificar(de_texto(para_texto(j.gravacao)), CLAI_TESTES_DADOS);
        checar(r == "replay ok: 320 passos, 2 entradas, 5 marcas conferidas", r);
    });
    teste("replay com entrada trocada aponta onde divergiu", [&] {
        Jogo j;
        partida(j);
        Gravacao g = de_texto(para_texto(j.gravacao));
        g.entradas[1].comando = "mover 0 1";  // passo 120
        std::string r = verificar(g, CLAI_TESTES_DADOS);
        checar(r == "replay divergiu entre os passos 120 e 180 (fase igual: a simulacao nao repetiu)", r);
    });
    teste("replay de outra versao da fase avisa", [&] {
        Jogo j;
        partida(j);
        j.gravacao.fase ^= 1;
        checar(contem(verificar(j.gravacao, CLAI_TESTES_DADOS), "a fase mudou desde a gravacao"), "fase");
    });
    teste("restaurar corta a gravacao e o replay continua valido", [] {
        Jogo j;
        carregar_padrao(j);
        responder(j, "passo 100");
        responder(j, "salvar");
        responder(j, "entrada 1 pular");
        responder(j, "passo 100");
        responder(j, "restaurar");
        responder(j, "entrada 1 mover 0 1");
        responder(j, "passo 100");
        checar(j.gravacao.entradas.size() == 1 && j.gravacao.entradas[0].comando == "mover 0 1", "gravacao nao cortou");
        std::string r = verificar(j.gravacao, CLAI_TESTES_DADOS);
        checar(contem(r, "replay ok: 200 passos, 1 entradas"), r);
    });
    teste("arquivo de replay com erro explica a linha", [] {
        std::string e = erro_de([] { de_texto("versao 1\nfase 00ff\nentrada 5 1\nfim 10\n"); });
        checar(e == "linha 3: entrada sem comando", e);
        e = erro_de([] { de_texto("versao 2\n"); });
        checar(contem(e, "versao 2 nao suportada"), e);
        e = erro_de([] { de_texto("versao 1\nvoar 3\n"); });
        checar(contem(e, "'voar' desconhecido"), e);
    });
    teste("replay de exemplo (gravado no Windows) confere tambem aqui", [] {
        Jogo j;
        carregar_padrao(j);
        std::string r = responder(j, "replay exemplo");
        checar(contem(r, "replay ok"), r);
    });

}

// Grava dados/replays/exemplo.txt (rodar no Windows; o Linux do GitHub precisa reproduzir igual).
void gravar_exemplo() {
    Jogo j;
    carregar_padrao(j);
    const char* roteiro[][2] = {{"40", "mover 1 0"}, {"90", "pular"}, {"150", "mover 0 -1"}, {"200", "pular"}, {"260", "mover -1 1"}};
    for (auto& r : roteiro) {
        responder(j, std::string("passo ") + std::to_string(std::stol(r[0]) - long(j.mundo.estado.passo)));
        responder(j, std::string("entrada 1 ") + r[1]);
    }
    responder(j, "passo 140");
    std::printf("%s\n", responder(j, "gravar_replay exemplo").c_str());
}

void testes_fim_de_linha() {
    teste("fim de linha do Windows nao muda a impressao da fase", [] {
        namespace fs = std::filesystem;
        std::string pasta = std::string(CLAI_FOTOS_FALHAS) + "/crlf";
        fs::create_directories(pasta);
        for (const char* a : {"/fase.lua", "/comportamentos.lua"}) {
            std::ifstream e(std::string(CLAI_TESTES_DADOS) + a, std::ios::binary);
            std::string t((std::istreambuf_iterator<char>(e)), {}), crlf;
            for (char c : t)
                if (c != '\r') crlf += (c == '\n' ? std::string("\r\n") : std::string(1, c));
            std::ofstream(pasta + a, std::ios::binary) << crlf;
        }
        Jogo a, b;
        carregar_padrao(a);
        carregar(b, pasta);
        checar(a.gravacao.fase == b.gravacao.fase, "impressoes diferentes");
    });
}
