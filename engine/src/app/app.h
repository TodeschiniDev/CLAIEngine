#pragma once
#include <string>

// Ponto de entrada de um jogo feito com a CLAIEngine. O main do jogo so preenche isto e chama executar().
struct GameConfig {
    std::string folder;   // pasta com level.lua e behaviors.lua
    std::string title;  // titulo da janela
    int port = 7777;    // conversa com o Claude (so nesta maquina)
    bool editor = true; // Tab abre o editor (o jogo distribuido sai com false)
};

// Sem argumentos: janela (placa de verdade), fase rodando, conversa aberta, recarga ao editar.
// --foto saida.png N: foto de teste (placa simulada) da fase no passo N, e sai.
int run(const GameConfig& config, int argc, char** argv);
