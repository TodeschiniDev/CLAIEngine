#pragma once
#include "world.h"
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

    // Roda codigo Lua. Na fase: seed(n), ground{}, box{...}, sphere{...}.
    void run_file(const std::string& path, World& m);
    void run_text(const std::string& source, const std::string& name, World& m);

    // Chama o comportamento de cada objeto, na ordem do estado.
    void run(World& m);

private:
    lua_State* L;
};

// Um passo completo: comportamentos (Lua) e depois fisica (C++).
void step(Scripts& s, World& m);
