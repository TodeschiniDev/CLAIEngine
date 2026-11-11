#pragma once
#include "fisica.h"
#include "registro.h"
#include "sorteio.h"
#include <cstdint>
#include <string>
#include <vector>

struct Objeto {
    std::string nome;
    uint32_t corpo = 0;          // componente de fisica (numero do corpo no Jolt)
    double meia_altura = 0;
    std::string comportamento;   // nome do comportamento em Lua; vazio = nenhum
    Forma forma = Forma::caixa;  // para desenhar
    float cor[3] = {0.8f, 0.8f, 0.8f};
};

// Entrada de um jogador, valida em um passo. Junto com a semente, e o que decide a partida.
struct Entrada {
    uint64_t passo = 0;
    int jogador = 1;
    std::string comando;  // ex.: "pular", "mover 1 0"
};

// Estado do jogo fora da fisica. Copiavel por atribuicao.
struct Estado {
    uint64_t passo = 0;
    Sorteio sorteio;
    std::vector<Objeto> objetos;   // ordem fixa: e nela que tudo e processado
    std::vector<Entrada> entradas;  // so as do passo em andamento
};

struct Mundo {
    Estado estado;
    Fisica fisica;
    Registro registro;  // fora do estado: nao afeta a simulacao
};

// Foto do mundo inteiro: estado + bytes da fisica.
struct Foto {
    Estado estado;
    std::string fisica;
};

constexpr double PASSO_SEGUNDOS = 1.0 / 60.0;

Foto fotografar(const Mundo& m);
void restaurar(Mundo& m, const Foto& f);
uint64_t impressao(const Mundo& m);  // resume o mundo inteiro num numero
Objeto* achar(Mundo& m, const std::string& nome);
