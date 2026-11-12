#include "comandos.h"
#include <algorithm>
#include <filesystem>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

const char* AJUDA =
    "comandos: onde <nome> | objetos | caminho <nome> <x> <y> <z> | passo [n] | entrada <jogador> <comando> | registros [n] | sons | pausar | "
    "continuar | salvar | restaurar | impressao | gravar_replay <nome> | replay <nome> | sair";

std::string hex(uint64_t v) {
    char buf[20];
    std::snprintf(buf, sizeof buf, "%016llx", (unsigned long long)v);
    return buf;
}

std::string ler_arquivo(const std::string& caminho) {
    std::ifstream f(caminho, std::ios::binary);
    if (!f) throw std::runtime_error("arquivo nao encontrado: " + caminho);
    std::stringstream ss;
    ss << f.rdbuf();
    std::string texto = ss.str();
    // Fim de linha do Windows (\r\n) vira \n: editar no Bloco de Notas nao muda a impressao da fase.
    texto.erase(std::remove(texto.begin(), texto.end(), '\r'), texto.end());
    return texto;
}

uint64_t impressao_texto(uint64_t h, const std::string& s) {
    for (unsigned char c : s) h = (h ^ c) * 1099511628211ull;
    return h;
}

std::string onde(Jogo& j, const std::string& nome) {
    Objeto* o = achar(j.mundo, nome);
    if (!o) return "erro: nao ha objeto '" + nome + "'. Use 'objetos' para ver a lista";
    Vetor p = j.mundo.fisica.posicao(o->corpo), v = j.mundo.fisica.velocidade(o->corpo);
    char buf[200];
    std::snprintf(buf, sizeof buf, " x=%.2f y=%.2f z=%.2f vel=%.2f,%.2f,%.2f", p.x, p.y, p.z, v.x, v.y, v.z);
    std::string r = nome + buf;
    if (j.mundo.fisica.apoiado(o->corpo, o->meia_altura)) r += " apoiado";
    if (j.mundo.fisica.dormindo(o->corpo)) r += " dormindo";
    for (const auto& [chave, v] : o->valores) {
        std::snprintf(buf, sizeof buf, "%.4g", v.numero);
        r += " " + chave + "=" + (v.texto ? v.str : std::string(buf));
    }
    return r;
}

// Pontos de virada do caminho do objeto ate x y z (so x e z, que o y segue o chao).
std::string caminho(Jogo& j, std::istringstream& in) {
    std::string nome;
    Vetor alvo;
    if (!(in >> nome >> alvo.x >> alvo.y >> alvo.z)) return "erro: exemplo: caminho sombra_1 0 1 2";
    Objeto* o = achar(j.mundo, nome);
    if (!o) return "erro: nao ha objeto '" + nome + "'";
    if (!j.mundo.navegacao.pronta()) return "erro: a fase nao tem navegacao{}";
    std::vector<Vetor> pts = j.mundo.navegacao.caminho(j.mundo.fisica.posicao(o->corpo), alvo);
    if (pts.empty()) return "sem caminho";
    std::string r = std::to_string(pts.size()) + " pontos:";
    char buf[48];
    for (const Vetor& p : pts) std::snprintf(buf, sizeof buf, " (%.2f %.2f)", p.x, p.z), r += buf;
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
    for (long i = 0; i < n; i++) avancar_um(j);
    return "passo " + std::to_string(j.mundo.estado.passo);
}

std::string entrada(Jogo& j, std::istringstream& resto) {
    Entrada e;
    if (!(resto >> e.jogador) || e.jogador < 1 || e.jogador > 8)
        return "erro: formato e 'entrada <jogador 1 a 8> <comando>'. Exemplo: entrada 1 pular";
    std::getline(resto >> std::ws, e.comando);
    if (e.comando.empty()) return "erro: falta o comando. Exemplo: entrada 1 pular";
    j.fila.push_back(e);
    return "entrada do jogador " + std::to_string(e.jogador) + " vale no passo " + std::to_string(j.mundo.estado.passo);
}

// Nome de replay: so letras, numeros, _ e -. Fica em <pasta>/replays/<nome>.txt
std::string caminho_replay(const Jogo& j, const std::string& nome) {
    if (nome.empty()) throw std::runtime_error("diga o nome do replay. Exemplo: gravar_replay teste1");
    for (char c : nome)
        if (!isalnum((unsigned char)c) && c != '_' && c != '-')
            throw std::runtime_error("nome de replay so pode ter letras, numeros, _ e -");
    return j.pasta + "/replays/" + nome + ".txt";
}

std::string gravar_replay(Jogo& j, const std::string& nome) {
    std::string caminho = caminho_replay(j, nome);
    std::ofstream f(caminho, std::ios::binary);
    if (!f) return "erro: nao consegui criar " + caminho + " (a pasta replays existe?)";
    f << para_texto(j.gravacao);
    return "replay '" + nome + "' gravado: " + std::to_string(j.gravacao.fim) + " passos, " +
           std::to_string(j.gravacao.entradas.size()) + " entradas";
}

}  // namespace

void carregar(Jogo& j, const std::string& pasta) {
    j.pasta = pasta;
    // ajustes.lua (opcional): numeros que o dono muda; vem antes, para os outros arquivos ja os verem.
    const std::string caminho_ajustes = pasta + "/ajustes.lua";
    std::string ajustes = std::filesystem::exists(caminho_ajustes) ? ler_arquivo(caminho_ajustes) : "";
    std::string comportamentos = ler_arquivo(pasta + "/comportamentos.lua");
    std::string fase = ler_arquivo(pasta + "/fase.lua");
    j.gravacao.fase = impressao_texto(impressao_texto(1469598103934665603ull, comportamentos), fase);
    if (!ajustes.empty()) {
        j.gravacao.fase = impressao_texto(j.gravacao.fase, ajustes);  // replay sabe se os ajustes mudaram
        j.scripts.rodar_texto(ajustes, "ajustes.lua", j.mundo);
    }
    j.scripts.rodar_texto(comportamentos, "comportamentos.lua", j.mundo);
    j.scripts.rodar_texto(fase, "fase.lua", j.mundo);
    j.mundo.carregando = false;
    construir_navegacao(j.mundo);
    j.mundo.registro.anotar(0, "fase carregada: " + std::to_string(j.mundo.estado.objetos.size()) + " objetos");
}

void avancar_um(Jogo& j) {
    Estado& e = j.mundo.estado;
    e.entradas.clear();
    for (Entrada& en : j.fila) {
        en.passo = e.passo;
        e.entradas.push_back(en);
        j.gravacao.entradas.push_back(en);
    }
    j.fila.clear();
    passo(j.scripts, j.mundo);
    e.entradas.clear();
    j.gravacao.fim = e.passo;
    if (e.passo % Gravacao::MARCA_A_CADA == 0) j.gravacao.marcas.push_back({e.passo, impressao(j.mundo)});
}

std::string verificar(const Gravacao& g, const std::string& pasta) {
    Jogo r;
    carregar(r, pasta);
    if (r.gravacao.fase != g.fase)
        return "replay nao confere: a fase mudou desde a gravacao (fase " + hex(g.fase) + ", agora " +
               hex(r.gravacao.fase) + ")";
    size_t proxima_entrada = 0, proxima_marca = 0;
    uint64_t ultima_igual = 0;
    while (r.mundo.estado.passo < g.fim) {
        uint64_t p = r.mundo.estado.passo;
        while (proxima_entrada < g.entradas.size() && g.entradas[proxima_entrada].passo == p)
            r.fila.push_back(g.entradas[proxima_entrada++]);
        avancar_um(r);
        if (proxima_marca < g.marcas.size() && g.marcas[proxima_marca].first == r.mundo.estado.passo) {
            if (g.marcas[proxima_marca].second != r.gravacao.marcas.back().second)
                return "replay divergiu entre os passos " + std::to_string(ultima_igual) + " e " +
                       std::to_string(r.mundo.estado.passo) + " (fase igual: a simulacao nao repetiu)";
            ultima_igual = r.mundo.estado.passo;
            proxima_marca++;
        }
    }
    return "replay ok: " + std::to_string(g.fim) + " passos, " + std::to_string(g.entradas.size()) + " entradas, " +
           std::to_string(proxima_marca) + " marcas conferidas";
}

std::string responder(Jogo& j, const std::string& linha) {
    std::istringstream in(linha);
    std::string cmd, arg;
    in >> cmd;
    const std::string passo_atual = std::to_string(j.mundo.estado.passo);
    try {
        if (cmd == "onde") return (in >> arg) ? onde(j, arg) : "erro: diga qual objeto. Exemplo: onde heroi";
        if (cmd == "objetos") return objetos(j);
        if (cmd == "caminho") return caminho(j, in);
        if (cmd == "passo") return avancar(j, in);
        if (cmd == "entrada") return entrada(j, in);
        if (cmd == "sons") {
            std::string r;
            const auto& t = j.mundo.sons_tocados;
            for (size_t i = t.size() > 10 ? t.size() - 10 : 0; i < t.size(); i++)
                r += (r.empty() ? "" : "; ") + std::string("passo ") + std::to_string(t[i].first) + " " + t[i].second;
            return r.empty() ? "nenhum som tocado" : r;
        }
        if (cmd == "registros") {
            long n = 5;
            if (!(in >> n) || n < 1) n = 5;
            return j.mundo.registro.ultimas(size_t(n > 50 ? 50 : n));
        }
        if (cmd == "pausar") { j.pausado = true; return "pausado no passo " + passo_atual; }
        if (cmd == "continuar") { j.pausado = false; return "rodando"; }
        if (cmd == "salvar") { j.salvo = fotografar(j.mundo); return "salvo no passo " + passo_atual; }
        if (cmd == "restaurar") {
            if (!j.salvo) return "erro: nada salvo ainda. Use 'salvar' antes";
            restaurar(j.mundo, *j.salvo);
            j.gravacao.cortar(j.mundo.estado.passo);
            j.fila.clear();
            j.mundo.registro.anotar(j.mundo.estado.passo, "restaurado (gravacao cortada aqui)");
            return "restaurado para o passo " + std::to_string(j.mundo.estado.passo);
        }
        if (cmd == "impressao") return "passo " + passo_atual + " impressao " + hex(impressao(j.mundo));
        if (cmd == "gravar_replay") { in >> arg; return gravar_replay(j, arg); }
        if (cmd == "replay") {
            in >> arg;
            return verificar(de_texto(ler_arquivo(caminho_replay(j, arg))), j.pasta);
        }
        if (cmd == "sair") { j.encerrar = true; return "tchau"; }
        if (cmd == "ajuda" || cmd.empty()) return AJUDA;
        return "erro: comando '" + cmd + "' desconhecido. " + AJUDA;
    } catch (const std::exception& e) {
        j.pausado = true;
        j.mundo.registro.anotar(j.mundo.estado.passo, std::string("erro: ") + e.what());
        return std::string("erro (jogo pausado): ") + e.what();
    }
}
