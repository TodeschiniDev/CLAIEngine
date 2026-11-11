#pragma once
#include "replay.h"
#include "script.h"
#include <optional>
#include <string>
#include <vector>

// Um jogo carregado: mundo, scripts, gravacao da partida e o que a conversa precisa.
struct Jogo {
    Mundo mundo;
    Scripts scripts;
    std::string pasta;
    std::vector<Entrada> fila;  // entradas que valem no proximo passo
    Gravacao gravacao;          // sempre gravando desde o carregamento
    std::optional<Foto> salvo;
    bool pausado = false;
    bool encerrar = false;
};

// Carrega comportamentos.lua e fase.lua da pasta.
void carregar(Jogo& j, const std::string& pasta);

// Um passo: aplica a fila de entradas, grava, roda comportamentos e fisica, poe marcas.
void avancar_um(Jogo& j);

// Reproduz uma gravacao num jogo novo e diz se deu igual (ou onde divergiu). Uma linha.
std::string verificar(const Gravacao& g, const std::string& pasta);

// Responde a uma linha de comando com uma resposta curta (uma linha).
std::string responder(Jogo& j, const std::string& linha);
