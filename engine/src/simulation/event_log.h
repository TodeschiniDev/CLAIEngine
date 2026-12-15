#pragma once
#include <cstdint>
#include <deque>
#include <string>

// Registros do jogo (log) em memoria: so as ultimas linhas. O Claude pergunta ("registros 5")
// instead of reading a huge file. Not part of the state: doesn't affect the simulation.
class EventLog {
public:
    void add(uint64_t step, const std::string& text) {
        lines.push_back("[" + std::to_string(step) + "] " + text);
        if (lines.size() > LIMIT) lines.pop_front();
    }

    // Ultimas n linhas numa linha so, separadas por " | ".
    std::string recent(size_t n) const {
        if (lines.empty()) return "nenhum registro";
        std::string r;
        for (size_t i = lines.size() > n ? lines.size() - n : 0; i < lines.size(); i++)
            r += (r.empty() ? "" : " | ") + lines[i];
        return r;
    }

private:
    static constexpr size_t LIMIT = 1000;
    std::deque<std::string> lines;
};
