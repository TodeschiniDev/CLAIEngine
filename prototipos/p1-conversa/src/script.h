#pragma once
#include "mundo.h"
#include <string>

struct lua_State;

// Lua "trancado": sem relogio, arquivos, sorteio proprio, corrotinas nem variaveis globais novas.
// O Lua nao guarda estado: os dados ficam no Estado (C++); o Lua so define comportamento.
class Scripts {
public:
    Scripts();
    ~Scripts();
    Scripts(const Scripts&) = delete;
    Scripts& operator=(const Scripts&) = delete;

    // Roda codigo Lua. Na fase, objeto{...} e semente(n) preenchem o estado.
    void rodar_arquivo(const std::string& caminho, Estado& e);
    void rodar_texto(const std::string& codigo, const std::string& nome, Estado& e);

    // Chama o comportamento de cada objeto, na ordem do estado.
    void executar(Estado& e);

private:
    lua_State* L;
};

// Um passo completo: comportamentos (Lua) e depois fisica (C++).
void passo(Scripts& s, Estado& e);
