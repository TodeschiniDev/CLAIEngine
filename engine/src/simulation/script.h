#pragma once
#include "world.h"
#include <string>

struct lua_State;

// Lua "trancado": sem relogio, arquivos, sorteio proprio, corrotinas nem variaveis globais novas;
// math.sin/cos/... and ^ use our own math (same on every system).
// Lua keeps no state: data lives in the World (C++); Lua only defines behavior.
class Scripts {
public:
    Scripts();
    ~Scripts();
    Scripts(const Scripts&) = delete;
    Scripts& operator=(const Scripts&) = delete;

    // Roda codigo Lua. Na fase: seed(n), ground{}, box{...}, sphere{...}.
    void run_text(const std::string& source, const std::string& name, World& m);

    // Calls each object's behavior, in state order.
    void run(World& m);

private:
    lua_State* L;
};

// Um passo completo: comportamentos (Lua) e depois fisica (C++).
void step(Scripts& s, World& m);
