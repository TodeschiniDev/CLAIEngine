#pragma once
#include "script.h"
#include <optional>
#include <string>

// Um jogo carregado: estado, scripts e o que a conversa precisa.
struct Jogo {
    Estado estado;
    Scripts scripts;
    std::optional<Estado> salvo;
    bool pausado = false;
    bool encerrar = false;
};

// Carrega comportamentos.lua e fase.lua da pasta.
void carregar(Jogo& j, const std::string& pasta);

// Responde a uma linha de comando com uma resposta curta (uma linha).
std::string responder(Jogo& j, const std::string& linha);
