// Apoio comum dos testes: registrar testes, checar, mensagens de erro.
#pragma once
#include "comandos.h"
#include <cstdio>
#include <functional>
#include <stdexcept>
#include <string>

inline int falhas = 0, total = 0;

inline void checar(bool ok, const std::string& o_que) {
    if (!ok) throw std::runtime_error(o_que);
}

inline void teste(const char* nome, const std::function<void()>& f) {
    total++;
    try {
        f();
    } catch (const std::exception& e) {
        falhas++;
        std::printf("FALHOU %s: %s\n", nome, e.what());
    }
}

inline bool contem(const std::string& texto, const std::string& trecho) { return texto.find(trecho) != std::string::npos; }

inline std::string erro_de(const std::function<void()>& f) {
    try {
        f();
    } catch (const std::exception& e) {
        return e.what();
    }
    return "(nenhum erro)";
}

inline std::string num(double v) {
    char b[40];
    std::snprintf(b, sizeof b, "%.17g", v);
    return b;
}

inline void carregar_padrao(Jogo& j) { carregar(j, CLAI_TESTES_DADOS); }
