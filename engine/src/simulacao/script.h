#pragma once
#include "mundo.h"
#include <string>

struct lua_State;

// Lua "trancado": sem relogio, arquivos, sorteio proprio, corrotinas nem variaveis globais novas;
// math.sin/cos/... e o operador ^ usam a matematica propria (iguais em qualquer sistema).
// O Lua nao guarda estado: os dados ficam no Mundo (C++); o Lua so define comportamento.
class Scripts {
public:
    Scripts();
    ~Scripts();
    Scripts(const Scripts&) = delete;
    Scripts& operator=(const Scripts&) = delete;

    // Roda codigo Lua. Na fase: semente(n), chao{}, caixa{...}, esfera{...}.
    void rodar_arquivo(const std::string& caminho, Mundo& m);
    void rodar_texto(const std::string& codigo, const std::string& nome, Mundo& m);

    // Chama o comportamento de cada objeto, na ordem do estado.
    void executar(Mundo& m);

private:
    lua_State* L;
};

// Um passo completo: comportamentos (Lua) e depois fisica (C++).
void passo(Scripts& s, Mundo& m);
