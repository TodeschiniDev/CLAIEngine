#pragma once
#include "mundo.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

// Gravacao de uma partida: impressao da fase, entradas dos jogadores e marcas (impressao do mundo
// a cada MARCA_A_CADA passos). Reproduzir = carregar a mesma fase e aplicar as mesmas entradas.
struct Gravacao {
    static constexpr int VERSAO = 1;
    static constexpr uint64_t MARCA_A_CADA = 60;  // 1 segundo
    uint64_t fase = 0;                             // impressao dos arquivos da fase
    std::vector<Entrada> entradas;                 // em ordem de passo
    std::vector<std::pair<uint64_t, uint64_t>> marcas;  // (passo, impressao)
    uint64_t fim = 0;                              // ultimo passo gravado

    // Volta a gravacao para o passo dado (usado ao restaurar uma foto).
    void cortar(uint64_t passo);
};

// Texto legivel, uma informacao por linha. de_texto lanca erro que explica a linha errada.
std::string para_texto(const Gravacao& g);
Gravacao de_texto(const std::string& texto);
