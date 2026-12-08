#include "replay.h"
#include <cstdio>
#include <sstream>
#include <stdexcept>

namespace {

std::string hex(uint64_t v) {
    char b[20];
    std::snprintf(b, sizeof b, "%016llx", (unsigned long long)v);
    return b;
}

uint64_t read_hex(std::istringstream& in, int line) {
    std::string s;
    in >> s;
    try {
        size_t used = 0;
        uint64_t v = std::stoull(s, &used, 16);
        if (used == s.size() && !s.empty()) return v;
    } catch (...) {
    }
    throw std::runtime_error("linha " + std::to_string(line) + ": esperava um numero hexadecimal, veio '" + s + "'");
}

}  // namespace

void Recording::truncate(uint64_t step) {
    while (!inputs.empty() && inputs.back().step >= step) inputs.pop_back();
    while (!checkpoints.empty() && checkpoints.back().first > step) checkpoints.pop_back();
    finish = step;
}

std::string to_text(const Recording& g) {
    std::string t = "# replay da CLAIEngine. Gerado pelo jogo; editar a mao invalida as marcas.\n";
    t += "version " + std::to_string(Recording::VERSION) + "\n";
    t += "level " + hex(g.level) + "\n";
    for (const InputEntry& e : g.inputs)
        t += "input " + std::to_string(e.step) + " " + std::to_string(e.player) + " " + e.command + "\n";
    for (const auto& [step, imp] : g.checkpoints) t += "checkpoint " + std::to_string(step) + " " + hex(imp) + "\n";
    t += "finish " + std::to_string(g.finish) + "\n";
    return t;
}

Recording from_text(const std::string& text) {
    Recording g;
    std::istringstream lines(text);
    std::string line;
    int n = 0;
    bool has_version = false, has_finish = false;
    while (std::getline(lines, line)) {
        n++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        std::string kind;
        in >> kind;
        auto error = [&](const std::string& msg) { return std::runtime_error("linha " + std::to_string(n) + ": " + msg); };
        if (kind == "version") {
            int v = 0;
            in >> v;
            if (v != Recording::VERSION)
                throw error("version " + std::to_string(v) + " nao suportada (esta engine le a version " +
                           std::to_string(Recording::VERSION) + ")");
            has_version = true;
        } else if (kind == "level") {
            g.level = read_hex(in, n);
        } else if (kind == "input") {
            InputEntry e;
            if (!(in >> e.step >> e.player)) throw error("formato e 'input <passo> <jogador> <comando>'");
            std::getline(in >> std::ws, e.command);
            if (e.command.empty()) throw error("input sem comando");
            if (!g.inputs.empty() && e.step < g.inputs.back().step) throw error("entradas fora de ordem de passo");
            g.inputs.push_back(e);
        } else if (kind == "checkpoint") {
            uint64_t p = 0;
            if (!(in >> p)) throw error("formato e 'checkpoint <passo> <impressao>'");
            g.checkpoints.push_back({p, read_hex(in, n)});
        } else if (kind == "finish") {
            if (!(in >> g.finish)) throw error("formato e 'finish <passo>'");
            has_finish = true;
        } else {
            throw error("'" + kind + "' desconhecido (esperava versao, fase, entrada, checkpoint ou fim)");
        }
    }
    if (!has_version) throw std::runtime_error("arquivo sem linha 'versao': nao parece um replay");
    if (!has_finish) throw std::runtime_error("arquivo sem linha 'fim': replay incompleto");
    return g;
}
