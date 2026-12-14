#pragma once
#include "replay.h"
#include "script.h"
#include <functional>
#include <optional>
#include <string>
#include <vector>

// Um jogo carregado: mundo, scripts, gravacao da partida e o que a conversa precisa.
struct Game {
    World world;
    Scripts scripts;
    std::string folder;
    std::vector<InputEntry> queue;  // entradas que valem no proximo passo
    Recording recording;          // sempre gravando desde o carregamento
    std::optional<Snapshot> saved;
    bool paused = false;
    bool quit = false;
    std::function<void(const Game&)> stepped;  // after each step of the command "step" (the app keeps it: rewind.h)
};

// Carrega behaviors.lua e level.lua da pasta.
void load(Game& j, const std::string& folder);

// Um passo: aplica a fila de entradas, grava, roda comportamentos e fisica, poe marcas.
void step_once(Game& j);

// Reproduz uma gravacao num jogo novo e diz se deu igual (ou onde divergiu). Uma linha.
std::string verify(const Recording& g, const std::string& folder);

// Responde a uma linha de comando com uma resposta curta (uma linha).
std::string respond(Game& j, const std::string& line);
// A test switch on or off (test_switches.cpp); the message says which and how it is now.
std::string toggle_switch(Game& j, const std::string& name);
