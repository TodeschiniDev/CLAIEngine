// Testes sem tela. Saida curta: "N ok" quando passa; so as falhas quando falha.
// --impressao: numeros que Windows e Linux precisam repetir.  --medir: custo por passo.
#include "comandos.h"
#include "matematica.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <stdexcept>
#include <string>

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

std::string num(double v) {
    char b[40];
    std::snprintf(b, sizeof b, "%.17g", v);
    return b;
}

// Erro relativo (ou absoluto perto de zero) entre a nossa funcao e a do sistema.
void comparar(const char* nome, double (*nossa)(double), double (*sistema)(double), double de, double ate,
              double tolerancia) {
    for (int i = 0; i <= 20000; i++) {
        double x = de + (ate - de) * i / 20000.0;
        double a = nossa(x), b = sistema(x);
        double erro = std::fabs(a - b) / (std::fabs(b) > 1 ? std::fabs(b) : 1);
        checar(erro <= tolerancia, std::string(nome) + "(" + num(x) + ") = " + num(a) + ", sistema " + num(b));
    }
}

uint64_t fnv(uint64_t h, double v) {
    unsigned char b[8];
    std::memcpy(b, &v, 8);
    for (unsigned char c : b) h = (h ^ c) * 1099511628211ull;
    return h;
}

uint64_t impressao_matematica() {
    uint64_t h = 1469598103934665603ull;
    for (int i = -5000; i <= 5000; i++) {
        double x = i * 0.0137;
        h = fnv(h, mat::sen(x * 10));
        h = fnv(h, mat::cos(x * 10));
        h = fnv(h, mat::tan(x));
        h = fnv(h, mat::atan2(x, 0.7 - x));
        h = fnv(h, mat::asen(x / 70));
        h = fnv(h, mat::acos(x / 70));
        h = fnv(h, mat::exp(x * 7));
        h = fnv(h, mat::log(std::fabs(x) * 100 + 1e-9));
        h = fnv(h, mat::pot(std::fabs(x) + 0.5, x));
    }
    return h;
}

void carregar_padrao(Jogo& j) { carregar(j, CLAI_PASTA_JOGO); }

uint64_t rodar(long passos, uint64_t semente = 0) {
    Jogo j;
    carregar_padrao(j);
    if (semente) j.mundo.estado.sorteio.s = semente;
    for (long i = 0; i < passos; i++) passo(j.scripts, j.mundo);
    return impressao(j.mundo);
}

double ms_desde(std::chrono::steady_clock::time_point t) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
}

void medir() {
    Jogo j;
    j.scripts.rodar_texto(
        "comportamento('empurrador', function(eu)\n"
        "  local x, y, z = jogo.posicao(eu)\n"
        "  if jogo.no_chao(eu) and jogo.sorteio() < 0.01 then jogo.impulso(eu, -x * 0.1, 3, -z * 0.1) end\n"
        "end)\n"
        "chao {}\n"
        "for i = 0, 24 do for k = 0, 19 do\n"
        "  caixa { nome = 'c'..i..'_'..k, x = i * 1.2 - 15, y = 0.5, z = k * 1.2 - 12, comportamento = 'empurrador' }\n"
        "end end\n",
        "medir.lua", j.mundo);
    const int N = 300;
    double lua = 0, fisica = 0;
    for (int i = 0; i < N; i++) {
        auto t = std::chrono::steady_clock::now();
        j.scripts.executar(j.mundo);
        lua += ms_desde(t);
        t = std::chrono::steady_clock::now();
        j.mundo.fisica.passo(PASSO_SEGUNDOS);
        fisica += ms_desde(t);
    }
    auto t = std::chrono::steady_clock::now();
    Foto f;
    for (int i = 0; i < 100; i++) f = fotografar(j.mundo);
    double foto = ms_desde(t) / 100;
    t = std::chrono::steady_clock::now();
    for (int i = 0; i < 100; i++) restaurar(j.mundo, f);
    double volta = ms_desde(t) / 100;
    std::printf("500 objetos com comportamento, por passo: lua %.3f ms, fisica %.3f ms (orcamento 16,7 ms)\n", lua / N,
                fisica / N);
    std::printf("foto: %zu KB, salvar %.3f ms, restaurar %.3f ms\n", f.fisica.size() / 1024, foto, volta);
}

}  // namespace

int main(int argc, char** argv) {
    std::string modo = argc > 1 ? argv[1] : "";
    if (modo == "--impressao") {
        std::printf("fisica %016llx matematica %016llx\n", (unsigned long long)rodar(1200),
                    (unsigned long long)impressao_matematica());
        return 0;
    }
    if (modo == "--medir") {
        medir();
        return 0;
    }

    // --- matematica propria ---
    teste("seno e cosseno proximos aos do sistema", [] {
        comparar("sen", mat::sen, [](double x) { return std::sin(x); }, -100, 100, 1e-14);
        comparar("cos", mat::cos, [](double x) { return std::cos(x); }, -100, 100, 1e-14);
        comparar("tan", mat::tan, [](double x) { return std::tan(x); }, -1.5, 1.5, 1e-14);
    });
    teste("arcos proximos aos do sistema", [] {
        comparar("atan", mat::atan, [](double x) { return std::atan(x); }, -50, 50, 1e-14);
        comparar("asen", mat::asen, [](double x) { return std::asin(x); }, -1, 1, 1e-14);
        comparar("acos", mat::acos, [](double x) { return std::acos(x); }, -1, 1, 1e-14);
        checar(std::fabs(mat::atan2(-1, -1) - std::atan2(-1.0, -1.0)) < 1e-15, "atan2 3o quadrante");
    });
    teste("exp e log proximos aos do sistema", [] {
        comparar("exp", mat::exp, [](double x) { return std::exp(x); }, -700, 700, 1e-13);
        comparar("log", mat::log, [](double x) { return std::log(x); }, 1e-6, 1e6, 1e-14);
    });
    teste("potencia: casos que importam", [] {
        checar(mat::pot(2, 10) == 1024 && mat::pot(-2, 3) == -8 && mat::pot(2, -2) == 0.25, "inteiros");
        checar(mat::pot(9, 0.5) == 3 && std::isnan(mat::pot(-2, 0.5)), "raiz");
        checar(std::fabs(mat::pot(2, 0.75) - std::pow(2.0, 0.75)) < 1e-14, "fracionario");
        checar(mat::sen(0) == 0 && mat::cos(0) == 1 && mat::exp(0) == 1 && mat::log(1) == 0, "valores exatos");
        checar(std::isnan(mat::sen(INFINITY)) && std::isnan(mat::log(-1)), "valores invalidos");
    });
    teste("Lua usa a matematica propria (math.sin e ^)", [] {
        Jogo j;
        j.scripts.rodar_texto("assert(math.sin(1) == " + num(mat::sen(1)) + ")\n" + "assert(2^0.75 == " +
                                  num(mat::pot(2, 0.75)) + ")\nassert(math.exp(1) == " + num(mat::exp(1)) + ")",
                              "t.lua", j.mundo);
    });

    // --- fisica 3D ---
    teste("fase carrega os objetos", [] {
        Jogo j;
        carregar_padrao(j);
        checar(contem(responder(j, "objetos"), "59 objetos: caixa_0_-1_-1"), responder(j, "objetos"));
    });
    teste("pilha fica de pe e bolas caem e param", [] {
        Jogo j;
        carregar_padrao(j);
        responder(j, "passo 900");
        Vetor topo = j.mundo.fisica.posicao(achar(j.mundo, "caixa_4_0_0")->corpo);
        checar(topo.y > 4.0, "a pilha caiu: topo em y=" + num(topo.y));
        Vetor b = j.mundo.fisica.posicao(achar(j.mundo, "bola_1")->corpo);
        checar(b.y < 6.0 && b.y > 0, "bola_1 em y=" + num(b.y));
    });
    teste("pulador pula sozinho (comportamento em Lua)", [] {
        Jogo j;
        carregar_padrao(j);
        uint32_t c = achar(j.mundo, "pulador")->corpo;
        double mais_alto = 0;
        for (int i = 0; i < 1800; i++) {
            passo(j.scripts, j.mundo);
            mais_alto = std::fmax(mais_alto, j.mundo.fisica.posicao(c).y);
        }
        checar(mais_alto > 1.0, "altura maxima " + num(mais_alto));
    });
    teste("mesma partida duas vezes da o mesmo resultado", [] { checar(rodar(1200) == rodar(1200), "impressoes diferentes"); });
    teste("semente diferente muda a partida", [] { checar(rodar(1200) != rodar(1200, 99), "impressoes iguais"); });
    teste("salvar e restaurar refaz igual (inclusive a fisica)", [] {
        Jogo j;
        carregar_padrao(j);
        responder(j, "passo 200");
        responder(j, "salvar");
        responder(j, "passo 600");
        std::string antes = responder(j, "impressao");
        checar(responder(j, "restaurar") == "restaurado para o passo 200", "restaurar");
        responder(j, "passo 600");
        checar(responder(j, "impressao") == antes, antes + " vs " + responder(j, "impressao"));
    });

    // --- Lua trancado e conversa ---
    teste("Lua sem os, io, require, load nem math.random", [] {
        Jogo j;
        j.scripts.rodar_texto("assert(os == nil and io == nil and require == nil and debug == nil)\n"
                              "assert(math.random == nil and load == nil and coroutine == nil)",
                              "t", j.mundo);
    });
    teste("global nova e estado escondido dao erro que ensina", [] {
        Jogo j;
        std::string e = erro_de([&] { j.scripts.rodar_texto("contador = 1", "t.lua", j.mundo); });
        checar(contem(e, "t.lua:1:") && contem(e, "'contador' nao e permitida"), e);
        e = erro_de([&] { j.scripts.rodar_texto("local n = 0\ncomportamento('c', function() n = n + 1 end)", "t.lua", j.mundo); });
        checar(contem(e, "usa a variavel 'n' de fora") && contem(e, "<const>"), e);
    });
    teste("fase com erro explica", [] {
        Jogo j;
        std::string e = erro_de([&] { j.scripts.rodar_texto("caixa { y = 1 }", "f.lua", j.mundo); });
        checar(contem(e, "f.lua:1:") && contem(e, "objeto sem nome. Exemplo: caixa {"), e);
        e = erro_de([&] { j.scripts.rodar_texto("esfera { nome = 'a', raio = 0 }", "f.lua", j.mundo); });
        checar(contem(e, "'raio' precisa ser maior que zero"), e);
    });
    teste("perguntas com resposta curta", [] {
        Jogo j;
        carregar_padrao(j);
        checar(responder(j, "onde pulador") == "pulador x=5.00 y=1.00 z=0.00 vel=0.00,0.00,0.00", responder(j, "onde pulador"));
        responder(j, "passo 600");
        checar(contem(responder(j, "onde caixa_0_0_0"), "apoiado"), responder(j, "onde caixa_0_0_0"));
        checar(contem(responder(j, "onde dragao"), "Use 'objetos'"), "objeto inexistente");
    });

    // --- entradas, registros e replay ---
    teste("entrada vale no passo seguinte e vira registro", [] {
        Jogo j;
        carregar_padrao(j);
        responder(j, "passo 30");
        checar(contem(responder(j, "entrada 1 pular"), "vale no passo 30"), "fila");
        double antes = j.mundo.fisica.posicao(achar(j.mundo, "heroi")->corpo).y;
        responder(j, "passo 10");
        checar(j.mundo.fisica.posicao(achar(j.mundo, "heroi")->corpo).y > antes + 0.3, "heroi nao subiu");
        responder(j, "entrada 1 voar");
        responder(j, "passo");
        std::string r = responder(j, "registros 2");
        checar(contem(r, "[30] heroi pulou") && contem(r, "[40] comando desconhecido para o heroi: 'voar'"), r);
    });
    teste("entrada errada explica o formato", [] {
        Jogo j;
        checar(contem(responder(j, "entrada 9 pular"), "jogador 1 a 8"), "jogador 9");
        checar(contem(responder(j, "entrada 1"), "falta o comando"), "sem comando");
    });
    auto partida = [](Jogo& j) {
        carregar_padrao(j);
        responder(j, "passo 50");
        responder(j, "entrada 1 mover 1 0");
        responder(j, "passo 70");
        responder(j, "entrada 1 pular");
        responder(j, "passo 200");
    };
    teste("replay da partida confere", [&] {
        Jogo j;
        partida(j);
        std::string r = verificar(de_texto(para_texto(j.gravacao)), CLAI_PASTA_JOGO);
        checar(r == "replay ok: 320 passos, 2 entradas, 5 marcas conferidas", r);
    });
    teste("replay com entrada trocada aponta onde divergiu", [&] {
        Jogo j;
        partida(j);
        Gravacao g = de_texto(para_texto(j.gravacao));
        g.entradas[1].comando = "mover 0 1";  // passo 120
        std::string r = verificar(g, CLAI_PASTA_JOGO);
        checar(r == "replay divergiu entre os passos 120 e 180 (fase igual: a simulacao nao repetiu)", r);
    });
    teste("replay de outra versao da fase avisa", [&] {
        Jogo j;
        partida(j);
        j.gravacao.fase ^= 1;
        checar(contem(verificar(j.gravacao, CLAI_PASTA_JOGO), "a fase mudou desde a gravacao"), "fase");
    });
    teste("restaurar corta a gravacao e o replay continua valido", [] {
        Jogo j;
        carregar_padrao(j);
        responder(j, "passo 100");
        responder(j, "salvar");
        responder(j, "entrada 1 pular");
        responder(j, "passo 100");
        responder(j, "restaurar");
        responder(j, "entrada 1 mover 0 1");
        responder(j, "passo 100");
        checar(j.gravacao.entradas.size() == 1 && j.gravacao.entradas[0].comando == "mover 0 1", "gravacao nao cortou");
        std::string r = verificar(j.gravacao, CLAI_PASTA_JOGO);
        checar(contem(r, "replay ok: 200 passos, 1 entradas"), r);
    });
    teste("arquivo de replay com erro explica a linha", [] {
        std::string e = erro_de([] { de_texto("versao 1\nfase 00ff\nentrada 5 1\nfim 10\n"); });
        checar(e == "linha 3: entrada sem comando", e);
        e = erro_de([] { de_texto("versao 2\n"); });
        checar(contem(e, "versao 2 nao suportada"), e);
        e = erro_de([] { de_texto("versao 1\nvoar 3\n"); });
        checar(contem(e, "'voar' desconhecido"), e);
    });
    teste("replay de exemplo (gravado no Windows) confere", [] {
        Jogo j;
        carregar_padrao(j);
        std::string r = responder(j, "replay exemplo");
        checar(contem(r, "replay ok"), r);
    });

    if (falhas) std::printf("%d de %d falharam\n", falhas, total);
    else std::printf("%d ok\n", total);
    return falhas ? 1 : 0;
}
