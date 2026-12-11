// The owner's numbers: tunable{} declares them (with a group, a range and what they do), tuning.lua keeps the
// owner's choices, the editor's Ajustes do jogo panel changes them while playing.
#include "world.h"
#include <cstdio>

void reset_tuning(World& m) {
    for (const Tunable& t : m.tunables) m.tuning[t.name] = Value{false, t.value, ""};
}

std::string set_tuning(World& m, const std::string& name, double value) {
    for (const Tunable& t : m.tunables)
        if (t.name == name) {
            if (value < t.min || value > t.max) return name + " vai de " + std::to_string(t.min) + " a " + std::to_string(t.max);
            m.tuning[name] = Value{false, value, ""};
            return "";
        }
    return "ajuste '" + name + "' nao existe (os do painel vem de tunable{} no jogo)";
}

std::string tuning_file(const World& m) {
    auto number = [](double v) {
        char b[32];
        std::snprintf(b, sizeof b, "%.4g", v);
        return std::string(b);
    };
    std::string out = "-- Seus numeros para o jogo (o painel Ajustes do jogo do editor escreve este arquivo). So o que\n"
                      "-- difere do numero do jogo; apague uma linha para voltar a ele.\ntuning {\n";
    std::string group;
    for (const Tunable& t : m.tunables) {
        auto v = m.tuning.find(t.name);
        if (v == m.tuning.end() || v->second.text || v->second.number == t.value) continue;
        if (t.group != group) out += "  -- " + (group = t.group) + "\n";
        out += "  " + t.name + " = " + number(v->second.number) + ",  -- " + t.text + " (jogo: " + number(t.value) + ")\n";
    }
    for (const auto& [name, v] : m.tuning) {  // numbers of the file the game does not declare: kept as they are
        bool declared = false;
        for (const Tunable& t : m.tunables) declared = declared || t.name == name;
        if (!declared) out += "  " + name + " = " + (v.text ? "\"" + v.str + "\"" : number(v.number)) + ",\n";
    }
    return out + "}\n";
}
