#include "comandos.h"
#include <cstdio>
#include <sstream>
#include <stdexcept>

namespace {

const char* AJUDA =
    "comandos: onde <nome> | objetos | passo [n] | pausar | continuar | salvar | restaurar | impressao | sair";

std::string fmt(const char* f, double a, double b, double c, double d) {
    char buf[160];
    std::snprintf(buf, sizeof buf, f, a, b, c, d);
    return buf;
}

std::string onde(Jogo& j, const std::string& nome) {
    Objeto* o = achar(j.estado, nome);
    if (!o) return "erro: nao ha objeto '" + nome + "'. Use 'objetos' para ver a lista";
    const Corpo& c = o->corpo;
    return nome + fmt(" x=%.2f y=%.2f vx=%.2f vy=%.2f", c.x, c.y, c.vx, c.vy) + (no_chao(c) ? " no_chao" : "");
}

std::string objetos(Jogo& j) {
    std::string r = std::to_string(j.estado.objetos.size()) + " objetos:";
    for (const Objeto& o : j.estado.objetos) r += " " + o.nome;
    return r;
}

std::string avancar(Jogo& j, std::istringstream& resto) {
    long n = 1;
    if (!(resto >> n)) n = 1;
    if (n < 1 || n > 100000) return "erro: passo aceita de 1 a 100000";
    for (long i = 0; i < n; i++) passo(j.scripts, j.estado);
    return "passo " + std::to_string(j.estado.passo);
}

std::string hex(uint64_t v) {
    char buf[20];
    std::snprintf(buf, sizeof buf, "%016llx", (unsigned long long)v);
    return buf;
}

}  // namespace

void carregar(Jogo& j, const std::string& pasta) {
    j.scripts.rodar_arquivo(pasta + "/comportamentos.lua", j.estado);
    j.scripts.rodar_arquivo(pasta + "/fase.lua", j.estado);
}

std::string responder(Jogo& j, const std::string& linha) {
    std::istringstream in(linha);
    std::string cmd, arg;
    in >> cmd;
    try {
        if (cmd == "onde") return (in >> arg) ? onde(j, arg) : "erro: diga qual objeto. Exemplo: onde bolinha";
        if (cmd == "objetos") return objetos(j);
        if (cmd == "passo") return avancar(j, in);
        if (cmd == "pausar") { j.pausado = true; return "pausado no passo " + std::to_string(j.estado.passo); }
        if (cmd == "continuar") { j.pausado = false; return "rodando"; }
        if (cmd == "salvar") { j.salvo = j.estado; return "salvo no passo " + std::to_string(j.estado.passo); }
        if (cmd == "restaurar") {
            if (!j.salvo) return "erro: nada salvo ainda. Use 'salvar' antes";
            j.estado = *j.salvo;
            return "restaurado para o passo " + std::to_string(j.estado.passo);
        }
        if (cmd == "impressao") return "passo " + std::to_string(j.estado.passo) + " impressao " + hex(impressao(j.estado));
        if (cmd == "sair") { j.encerrar = true; return "tchau"; }
        if (cmd == "ajuda" || cmd.empty()) return AJUDA;
        return "erro: comando '" + cmd + "' desconhecido. " + AJUDA;
    } catch (const std::exception& e) {
        j.pausado = true;
        return std::string("erro no script (jogo pausado): ") + e.what();
    }
}
