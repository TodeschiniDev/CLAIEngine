// Apoio comum dos testes: registrar testes, checar, mensagens de erro.
#pragma once
#include "commands.h"
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <stdexcept>
#include <string>

inline int failures = 0, total = 0;

inline void check(bool ok, const std::string& desc) {
    if (!ok) throw std::runtime_error(desc);
}

// TEST_NAMES=1 prints each test before running it (to find one that crashes).
inline void test(const char* name, const std::function<void()>& f) {
    total++;
    if (std::getenv("TEST_NAMES")) std::printf("... %s\n", name), std::fflush(stdout);
    try {
        f();
    } catch (const std::exception& e) {
        failures++;
        std::printf("FALHOU %s: %s\n", name, e.what());
    }
}

inline bool contains(const std::string& text, const std::string& fragment) { return text.find(fragment) != std::string::npos; }

inline std::string error_of(const std::function<void()>& f) {
    try {
        f();
    } catch (const std::exception& e) {
        return e.what();
    }
    return "(nenhum erro)";
}

static inline std::string num(double v) {
    char b[40];
    std::snprintf(b, sizeof b, "%.17g", v);
    return b;
}

inline void load_default(Game& j) { load(j, CLAI_TEST_DATA); }
