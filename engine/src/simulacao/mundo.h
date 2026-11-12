#pragma once
#include "apresentacao.h"
#include "fisica.h"
#include "navegacao.h"
#include "registro.h"
#include "sorteio.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

// Valor guardado num objeto pelos comportamentos (numero ou texto). Faz parte do estado.
struct Valor {
    bool texto = false;
    double numero = 0;
    std::string str;
};

struct Objeto {
    std::string nome;
    uint32_t corpo = 0;          // componente de fisica (numero do corpo no Jolt)
    double meia_altura = 0;
    std::string comportamento;   // nome do comportamento em Lua; vazio = nenhum
    Forma forma = Forma::caixa;  // para desenhar e para recriar o corpo
    float cor[3] = {0.8f, 0.8f, 0.8f};
    bool movel = true;
    Vetor origem;                 // onde nasceu (recriar corpos parados ao restaurar)
    std::map<std::string, Valor> valores;  // jogo.valor / jogo.definir (ordem fixa: por nome)
};

// Entrada de um jogador, valida em um passo. Junto com a semente, e o que decide a partida.
struct Entrada {
    uint64_t passo = 0;
    int jogador = 1;
    std::string comando;  // ex.: "pular", "mover 1 0"
};

// Estado do jogo fora da fisica. Copiavel por atribuicao.
struct Estado {
    uint64_t passo = 0;
    Sorteio sorteio;
    std::vector<Objeto> objetos;   // ordem fixa: e nela que tudo e processado
    std::vector<Entrada> entradas;  // so as do passo em andamento
    // Numeros dos corpos da fisica: escolhidos aqui (e nao pelo Jolt) para a foto recriar os mesmos.
    uint32_t proximo_corpo = 0;
    std::vector<uint32_t> corpos_livres;
    uint64_t criados = 0;  // para dar nome a objeto criado sem nome
    std::string fim;       // jogo.fim(chave): a partida acabou (ex.: "amanheceu"); vazio = em andamento
};

struct Mundo {
    Estado estado;
    Fisica fisica;
    Registro registro;  // fora do estado: nao afeta a simulacao
    Ambiente ambiente;
    std::vector<Luz> luzes;
    Farol farol;
    std::vector<Painel> paineis;
    std::vector<Enfeite> enfeites;
    // Numeros do jogo que o dono muda sem programar (ajustes.lua). Fixos durante a partida.
    std::map<std::string, Valor> ajustes;
    Textos textos;
    MenuInicial menu_inicial;
    std::vector<ReceitaSom> receitas_som;
    std::vector<std::string> sons_pendentes;                      // jogo.som(): a aplicacao toca e limpa
    std::vector<std::pair<uint64_t, std::string>> sons_tocados;  // ultimos 50 (passo, nome), para a conversa
    // Mapa de caminhos: feito ao fim do carregamento, com os objetos parados (nao muda depois).
    ConfigNavegacao config_navegacao;
    Navegacao navegacao;
    bool carregando = true;  // fase sendo carregada: caixa{} e esfera{} criam na hora
    // Pedidos feitos pelos comportamentos durante o passo; valem no fim dele, nesta ordem.
    std::vector<Objeto> a_criar;
    std::vector<std::string> a_destruir;
};

// Foto do mundo inteiro: estado + bytes da fisica.
struct Foto {
    Estado estado;
    std::string fisica;
};

constexpr double PASSO_SEGUNDOS = 1.0 / 60.0;

Foto fotografar(const Mundo& m);
void restaurar(Mundo& m, const Foto& f);
uint64_t impressao(const Mundo& m);  // resume o mundo inteiro num numero
Objeto* achar(Mundo& m, const std::string& nome);

// Cria o objeto (e o corpo dele) agora. Use durante o carregamento; na partida, via a_criar.
void adicionar(Mundo& m, Objeto o);
// Faz o mapa de caminhos, se a fase pediu navegacao{}. Erro vira excecao.
void construir_navegacao(Mundo& m);
// Aplica os pedidos do passo: primeiro destruir, depois criar, na ordem em que foram feitos.
void aplicar_pedidos(Mundo& m);
