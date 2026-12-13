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
// --photo out.png N: foto de teste (placa simulada) da fase no passo N, e sai.
// --robot: the level's robot{} plays. --port N: conversation there instead (Claude's tests, tools/game_test.py).
int run(const GameConfig& config, int argc, char** argv);

// What the window says (the same lines as the console), also kept in a file next to the game folder: the
// owner opens the game from the Explorer, its console closes with it, and the file tells Claude afterwards
// what happened and in what order. Each opening starts the file over.
void session_log_open(const std::string& path);
void session_log(const std::string& text);  // prints it and adds it to the file (with the time)
// A box with the error (Windows): a game built without a console would just not open. Waits for the OK.
void error_box(const std::string& title, const std::string& text);

// --photo out.png [steps] [width] [height] [yaw] (app_photo.cpp).
int test_photo(const GameConfig& cfg, const std::string& out, long steps, int width, int height, float yaw);

// The window, until it closes (app.cpp). own_port: the port was asked for, so it is an error when it is taken.
int window(const GameConfig& cfg, bool robot, bool own_port);
