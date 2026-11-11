#pragma once
#include <string>

// Ponto de entrada de um jogo feito com a CLAIEngine. O main do jogo so preenche isto e chama executar().
struct ConfigJogo {
    std::string pasta;   // pasta com fase.lua e comportamentos.lua
    std::string titulo;  // titulo da janela
    int porta = 7777;    // conversa com o Claude (so nesta maquina)
};

// Sem argumentos: janela (placa de verdade), fase rodando, conversa aberta, recarga ao editar.
// --foto saida.png N: foto de teste (placa simulada) da fase no passo N, e sai.
int executar(const ConfigJogo& config, int argc, char** argv);
