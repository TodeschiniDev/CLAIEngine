#include "comandos.h"
#include <cstdio>
#include <sstream>
#include <stdexcept>

namespace {

const char* AJUDA =
    "comandos: onde <nome> | objetos | passo [n] | pausar | continuar | salvar | restaurar | impressao | sair";

std::string onde(Jogo& j, const std::string& nome) {
    Objeto* o = achar(j.mundo, nome);
    if (!o) return "erro: nao ha objeto '" + nome + "'. Use 'objetos' para ver a lista";
    Vetor p = j.mundo.fisica.posicao(o->corpo), v = j.mundo.fisica.velocidade(o->corpo);
    char buf[200];
    std::snprintf(buf, sizeof buf, " x=%.2f y=%.2f z=%.2f vel=%.2f,%.2f,%.2f", p.x, p.y, p.z, v.x, v.y, v.z);
    std::string r = nome + buf;
    if (j.mundo.fisica.apoiado(o->corpo, o->meia_altura)) r += " apoiado";
    if (j.mundo.fisica.dormindo(o->corpo)) r += " dormindo";
    return r;
}

std::string objetos(Jogo& j) {
    const auto& lista = j.mundo.estado.objetos;
    std::string r = std::to_string(lista.size()) + " objetos:";
    for (size_t i = 0; i < lista.size() && i < 20; i++) r += " " + lista[i].nome;
    if (lista.size() > 20) r += " ...";
    return r;
}

std::string avancar(Jogo& j, std::istringstream& resto) {
    long n = 1;
    if (!(resto >> n)) n = 1;
    if (n < 1 || n > 100000) return "erro: passo aceita de 1 a 100000";
    for (long i = 0; i < n; i++) passo(j.scripts, j.mundo);
    return "passo " + std::to_string(j.mundo.estado.passo);
}

std::string hex(uint64_t v) {
    char buf[20];
    std::snprintf(buf, sizeof buf, "%016llx", (unsigned long long)v);
    return buf;
}

}  // namespace

void carregar(Jogo& j, const std::string& pasta) {
    j.scripts.rodar_arquivo(pasta + "/comportamentos.lua", j.mundo);
    j.scripts.rodar_arquivo(pasta + "/fase.lua", j.mundo);
}

std::string responder(Jogo& j, const std::string& linha) {
    std::istringstream in(linha);
    std::string cmd, arg;
    in >> cmd;
    const std::string passo_atual = std::to_string(j.mundo.estado.passo);
    try {
        if (cmd == "onde") return (in >> arg) ? onde(j, arg) : "erro: diga qual objeto. Exemplo: onde bola";
        if (cmd == "objetos") return objetos(j);
        if (cmd == "passo") return avancar(j, in);
        if (cmd == "pausar") { j.pausado = true; return "pausado no passo " + passo_atual; }
        if (cmd == "continuar") { j.pausado = false; return "rodando"; }
        if (cmd == "salvar") { j.salvo = fotografar(j.mundo); return "salvo no passo " + passo_atual; }
        if (cmd == "restaurar") {
            if (!j.salvo) return "erro: nada salvo ainda. Use 'salvar' antes";
            restaurar(j.mundo, *j.salvo);
            return "restaurado para o passo " + std::to_string(j.mundo.estado.passo);
        }
        if (cmd == "impressao") return "passo " + passo_atual + " impressao " + hex(impressao(j.mundo));
        if (cmd == "sair") { j.encerrar = true; return "tchau"; }
        if (cmd == "ajuda" || cmd.empty()) return AJUDA;
        return "erro: comando '" + cmd + "' desconhecido. " + AJUDA;
    } catch (const std::exception& e) {
        j.pausado = true;
        return std::string("erro no script (jogo pausado): ") + e.what();
    }
}
