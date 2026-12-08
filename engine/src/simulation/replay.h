#pragma once
#include "world.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

// Gravacao de uma partida: impressao da fase, entradas dos jogadores e marcas (impressao do mundo
// a cada MARCA_A_CADA passos). Reproduzir = carregar a mesma fase e aplicar as mesmas entradas.
struct Recording {
    static constexpr int VERSION = 1;
    static constexpr uint64_t CHECKPOINT_EVERY = 60;  // 1 segundo
    uint64_t level = 0;                             // impressao dos arquivos da fase
    std::vector<InputEntry> inputs;                 // em ordem de passo
    std::vector<std::pair<uint64_t, uint64_t>> checkpoints;  // (passo, impressao)
    uint64_t finish = 0;                              // ultimo passo gravado

    // Volta a gravacao para o passo dado (usado ao restaurar uma foto).
    void truncate(uint64_t step);
};

// Texto legivel, uma informacao por linha. de_texto lanca erro que explica a linha errada.
std::string to_text(const Recording& g);
Recording from_text(const std::string& text);
