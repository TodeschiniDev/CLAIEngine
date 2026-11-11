// Testes sem tela. Saida curta: "N ok" quando passa; so as falhas quando falha.
#include "comandos.h"
#include <cstdio>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int falhas = 0, total = 0;

void checar(bool ok, const std::string& o_que) {
    if (!ok) throw std::runtime_error(o_que);
}

void teste(const char* nome, const std::function<void()>& f) {
    total++;
    try {
        f();
    } catch (const std::exception& e) {
        falhas++;
        std::printf("FALHOU %s: %s\n", nome, e.what());
    }
}

bool contem(const std::string& texto, const std::string& trecho) { return texto.find(trecho) != std::string::npos; }

std::string erro_de(const std::function<void()>& f) {
    try {
        f();
    } catch (const std::exception& e) {
        return e.what();
    }
    return "(nenhum erro)";
}

uint64_t rodar(long passos, uint64_t semente = 0) {
    Jogo j;
    carregar(j, CLAI_PASTA_JOGO);
    if (semente) j.estado.sorteio.s = semente;
    for (long i = 0; i < passos; i++) passo(j.scripts, j.estado);
    return impressao(j.estado);
}

}  // namespace

int main(int argc, char** argv) {
    // Usado pelos testes no GitHub: Windows e Linux precisam imprimir o mesmo numero.
    if (argc > 1 && std::string(argv[1]) == "--impressao") {
        std::printf("%016llx\n", (unsigned long long)rodar(3000));
        return 0;
    }
    teste("sorteio repete com a mesma semente", [] {
        Sorteio a{7}, b{7};
        for (int i = 0; i < 100; i++) checar(a.proximo() == b.proximo(), "sequencias diferentes");
    });
    teste("fase carrega os objetos", [] {
        Jogo j;
        carregar(j, CLAI_PASTA_JOGO);
        checar(responder(j, "objetos") == "2 objetos: bolinha pedra", responder(j, "objetos"));
    });
    teste("pedra cai e para no chao", [] {
        Jogo j;
        carregar(j, CLAI_PASTA_JOGO);
        responder(j, "passo 1200");
        checar(contem(responder(j, "onde pedra"), "y=0.00 vx=0.00 vy=0.00 no_chao"), responder(j, "onde pedra"));
    });
    teste("bolinha pula sozinha (comportamento em Lua)", [] {
        Jogo j;
        carregar(j, CLAI_PASTA_JOGO);
        int pulos = 0;
        bool estava_no_chao = false;
        for (int i = 0; i < 3000; i++) {
            passo(j.scripts, j.estado);
            const Corpo& c = j.estado.objetos[0].corpo;
            if (estava_no_chao && c.vy > 0) pulos++;
            estava_no_chao = no_chao(c);
        }
        checar(pulos > 3, "pulou " + std::to_string(pulos) + " vezes");
    });
    teste("mesma partida duas vezes da o mesmo resultado", [] { checar(rodar(3000) == rodar(3000), "impressoes diferentes"); });
    teste("semente diferente muda a partida", [] { checar(rodar(3000) != rodar(3000, 99), "impressoes iguais"); });
    teste("salvar e restaurar refaz igual", [] {
        Jogo j;
        carregar(j, CLAI_PASTA_JOGO);
        responder(j, "passo 500");
        responder(j, "salvar");
        responder(j, "passo 1000");
        std::string antes = responder(j, "impressao");
        checar(responder(j, "restaurar") == "restaurado para o passo 500", "restaurar");
        responder(j, "passo 1000");
        checar(responder(j, "impressao") == antes, antes + " vs " + responder(j, "impressao"));
    });
    teste("Lua sem os, io, require nem math.random", [] {
        Jogo j;
        j.scripts.rodar_texto("assert(os == nil and io == nil and require == nil and debug == nil)", "t", j.estado);
        j.scripts.rodar_texto("assert(math.random == nil and load == nil and coroutine == nil)", "t", j.estado);
    });
    teste("global nova da erro que ensina", [] {
        Jogo j;
        std::string e = erro_de([&] { j.scripts.rodar_texto("contador = 1", "t.lua", j.estado); });
        checar(contem(e, "t.lua:1:") && contem(e, "'contador' nao e permitida") && contem(e, "local contador"), e);
    });
    teste("comportamento com estado escondido da erro que ensina", [] {
        Jogo j;
        std::string e = erro_de([&] {
            j.scripts.rodar_texto("local n = 0\ncomportamento('c', function(eu) n = n + 1 end)", "t.lua", j.estado);
        });
        checar(contem(e, "usa a variavel 'n' de fora") && contem(e, "<const>"), e);
    });
    teste("comportamento pode usar funcao auxiliar sem estado", [] {
        Jogo j;
        j.scripts.rodar_texto("local function dobro(x) return 2*x end\n"
                              "comportamento('c', function(eu) jogo.impulso(eu, dobro(1), 0) end)\n"
                              "objeto { nome = 'a', comportamento = 'c' }",
                              "t.lua", j.estado);
        j.scripts.executar(j.estado);
        checar(j.estado.objetos[0].corpo.vx == 2.0, "vx errado");
    });
    teste("nao da para destrancar com setmetatable", [] {
        Jogo j;
        std::string e = erro_de([&] { j.scripts.rodar_texto("setmetatable(_G, nil)", "t.lua", j.estado); });
        checar(contem(e, "protected metatable"), e);
    });
    teste("comportamento inexistente avisa como definir", [] {
        Jogo j;
        j.scripts.rodar_texto("objeto { nome = 'a', comportamento = 'voar' }", "t.lua", j.estado);
        std::string e = erro_de([&] { j.scripts.executar(j.estado); });
        checar(contem(e, "'voar'") && contem(e, "comportamento(\"voar\""), e);
    });
    teste("erro de script pausa o jogo e explica", [] {
        Jogo j;
        j.scripts.rodar_texto("comportamento('c', function(eu) jogo.impulso(eu, 'x', 0) end)\n"
                              "objeto { nome = 'a', comportamento = 'c' }", "t.lua", j.estado);
        std::string r = responder(j, "passo");
        checar(j.pausado && contem(r, "jogo pausado") && contem(r, "t.lua:1:"), r);
    });
    teste("perguntas com resposta curta", [] {
        Jogo j;
        carregar(j, CLAI_PASTA_JOGO);
        checar(responder(j, "onde bolinha") == "bolinha x=0.00 y=10.00 vx=0.00 vy=0.00", responder(j, "onde bolinha"));
        checar(contem(responder(j, "onde dragao"), "Use 'objetos'"), "objeto inexistente");
        checar(contem(responder(j, "voar"), "desconhecido. comandos:"), "comando desconhecido");
        checar(responder(j, "restaurar") == "erro: nada salvo ainda. Use 'salvar' antes", "restaurar sem salvar");
    });

    if (falhas) std::printf("%d de %d falharam\n", falhas, total);
    else std::printf("%d ok\n", total);
    return falhas ? 1 : 0;
}
