#pragma once
#include "sorteio.h"
#include <cstdint>
#include <string>
#include <vector>

// Componente de corpo: posicao e velocidade (2D basta para o prototipo).
struct Corpo {
    double x = 0, y = 0, vx = 0, vy = 0;
};

struct Objeto {
    std::string nome;
    Corpo corpo;
    std::string comportamento;  // nome do comportamento em Lua; vazio = nenhum
};

// Estado inteiro do jogo. Copiar = salvar; atribuir de volta = restaurar.
struct Estado {
    uint64_t passo = 0;
    Sorteio sorteio;
    std::vector<Objeto> objetos;  // ordem fixa: e nela que tudo e processado
};

constexpr double PASSO_SEGUNDOS = 1.0 / 60.0;

// Fisica do passo (sem Lua): gravidade e quique no chao y = 0.
void fisica(Estado& e);
bool no_chao(const Corpo& c);
Objeto* achar(Estado& e, const std::string& nome);

// Impressao digital do estado: igual se e somente se (na pratica) os estados forem iguais.
uint64_t impressao(const Estado& e);
