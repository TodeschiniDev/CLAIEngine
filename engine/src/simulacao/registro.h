#pragma once
#include <cstdint>
#include <deque>
#include <string>

// Registros do jogo (log) em memoria: so as ultimas linhas. O Claude pergunta ("registros 5")
// em vez de ler um arquivo enorme. Nao faz parte do estado: nao afeta a simulacao.
class Registro {
public:
    void anotar(uint64_t passo, const std::string& texto) {
        linhas.push_back("[" + std::to_string(passo) + "] " + texto);
        if (linhas.size() > LIMITE) linhas.pop_front();
    }

    // Ultimas n linhas numa linha so, separadas por " | ".
    std::string ultimas(size_t n) const {
        if (linhas.empty()) return "nenhum registro";
        std::string r;
        for (size_t i = linhas.size() > n ? linhas.size() - n : 0; i < linhas.size(); i++)
            r += (r.empty() ? "" : " | ") + linhas[i];
        return r;
    }

private:
    static constexpr size_t LIMITE = 1000;
    std::deque<std::string> linhas;
};
