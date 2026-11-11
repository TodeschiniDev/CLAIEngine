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

uint64_t ler_hex(std::istringstream& in, int linha) {
    std::string s;
    in >> s;
    try {
        size_t usados = 0;
        uint64_t v = std::stoull(s, &usados, 16);
        if (usados == s.size() && !s.empty()) return v;
    } catch (...) {
    }
    throw std::runtime_error("linha " + std::to_string(linha) + ": esperava um numero hexadecimal, veio '" + s + "'");
}

}  // namespace

void Gravacao::cortar(uint64_t passo) {
    while (!entradas.empty() && entradas.back().passo >= passo) entradas.pop_back();
    while (!marcas.empty() && marcas.back().first > passo) marcas.pop_back();
    fim = passo;
}

std::string para_texto(const Gravacao& g) {
    std::string t = "# replay da CLAIEngine. Gerado pelo jogo; editar a mao invalida as marcas.\n";
    t += "versao " + std::to_string(Gravacao::VERSAO) + "\n";
    t += "fase " + hex(g.fase) + "\n";
    for (const Entrada& e : g.entradas)
        t += "entrada " + std::to_string(e.passo) + " " + std::to_string(e.jogador) + " " + e.comando + "\n";
    for (const auto& [passo, imp] : g.marcas) t += "marca " + std::to_string(passo) + " " + hex(imp) + "\n";
    t += "fim " + std::to_string(g.fim) + "\n";
    return t;
}

Gravacao de_texto(const std::string& texto) {
    Gravacao g;
    std::istringstream linhas(texto);
    std::string linha;
    int n = 0;
    bool tem_versao = false, tem_fim = false;
    while (std::getline(linhas, linha)) {
        n++;
        if (!linha.empty() && linha.back() == '\r') linha.pop_back();
        if (linha.empty() || linha[0] == '#') continue;
        std::istringstream in(linha);
        std::string tipo;
        in >> tipo;
        auto erro = [&](const std::string& msg) { return std::runtime_error("linha " + std::to_string(n) + ": " + msg); };
        if (tipo == "versao") {
            int v = 0;
            in >> v;
            if (v != Gravacao::VERSAO)
                throw erro("versao " + std::to_string(v) + " nao suportada (esta engine le a versao " +
                           std::to_string(Gravacao::VERSAO) + ")");
            tem_versao = true;
        } else if (tipo == "fase") {
            g.fase = ler_hex(in, n);
        } else if (tipo == "entrada") {
            Entrada e;
            if (!(in >> e.passo >> e.jogador)) throw erro("formato e 'entrada <passo> <jogador> <comando>'");
            std::getline(in >> std::ws, e.comando);
            if (e.comando.empty()) throw erro("entrada sem comando");
            if (!g.entradas.empty() && e.passo < g.entradas.back().passo) throw erro("entradas fora de ordem de passo");
            g.entradas.push_back(e);
        } else if (tipo == "marca") {
            uint64_t p = 0;
            if (!(in >> p)) throw erro("formato e 'marca <passo> <impressao>'");
            g.marcas.push_back({p, ler_hex(in, n)});
        } else if (tipo == "fim") {
            if (!(in >> g.fim)) throw erro("formato e 'fim <passo>'");
            tem_fim = true;
        } else {
            throw erro("'" + tipo + "' desconhecido (esperava versao, fase, entrada, marca ou fim)");
        }
    }
    if (!tem_versao) throw std::runtime_error("arquivo sem linha 'versao': nao parece um replay");
    if (!tem_fim) throw std::runtime_error("arquivo sem linha 'fim': replay incompleto");
    return g;
}
