// Apresentacao definida na fase: luzes, ceu, paineis, sons, textos. Nao muda a partida (fica fora do estado).
#pragma once
#include "fisica.h"
#include <map>
#include <string>
#include <vector>

// Luz pontual: presa a um objeto (segue ele) ou parada em x, y, z.
struct Luz {
    std::string objeto;
    Vetor pos;
    float cor[3] = {1, 0.85f, 0.6f};
    double alcance = 5, intensidade = 1;
    double borda = 0;  // 0 = esmaece aos poucos; ex. 0.2 = forte ate os ultimos 20% do alcance (disco nitido)
    // Opcional: nome de um valor do objeto (ex.: "oleo"). Abaixo de 'reserva' a luz enfraquece; em 0, apaga.
    std::string combustivel;
    double reserva = 20;
};
// Enfeite: peca so de desenho (sem fisica), presa a um objeto. Ex.: a lanterna na mao do faroleiro.
struct Enfeite {
    std::string objeto;
    Forma forma = Forma::caixa;
    double tamanho = 0.1;  // metade da aresta ou raio
    Vetor desvio;          // posicao em relacao ao centro do objeto (nao gira com ele)
    float cor[3] = {1, 1, 1};
    double brilho = 0;     // 1 = brilha sozinho
};
// Farol: feixe que gira em volta do eixo vertical. Angulo vem do passo (igual em todas as maquinas).
struct Farol {
    bool existe = false;
    std::string objeto;
    Vetor pos;
    float cor[3] = {1, 0.9f, 0.6f};
    double alcance = 30, intensidade = 3, abertura = 0.35, giro = 0.8, inclinacao = -0.12;  // radianos, rad/s
    std::string combustivel;  // como na Luz
    double reserva = 20;
};
// Painel na tela: rotulo e barra de um valor de um objeto (ex.: o oleo da lampada). Posicao em fracao da tela.
struct Painel {
    std::string objeto, valor, rotulo;
    double maximo = 100, x = 0.03, y = 0.04, largura = 0.22;
    float cor[3] = {1, 0.8f, 0.4f};
};
// Receita de som, definida na fase com som{} (o som e gerado, nao gravado). Apresentacao: nao muda a partida.
struct ReceitaSom {
    std::string nome;
    std::string tipo = "tom";  // "tom" (nota que se apaga) ou "ruido" (mar, vento, sopro)
    double frequencia = 220, duracao = 0.5, volume = 0.1, ataque = 0.01;
    double suave = 0.5;    // ruido: 0 = chiado, perto de 1 = grave e abafado
    bool repetir = false;  // toca em laco desde o comeco da partida (ambiente)
};
// Ceu que muda com o tempo (ex.: amanhecer): de 'de' ate 'ate' segundos, vai do ambiente{} para este.
struct MudancaAmbiente {
    bool existe = false;
    double de = 0, ate = 0;
    float ceu[3] = {0, 0, 0}, nevoa[3] = {0, 0, 0};
    double luz_geral = 0, sol = 0;
};
struct Ambiente {
    float ceu[3] = {0.55f, 0.7f, 0.85f};
    float nevoa[3] = {0.55f, 0.7f, 0.85f};
    double nevoa_inicio = 0, nevoa_fim = 0;  // fim <= inicio: sem nevoa
    double luz_geral = 0.35, sol = 0.65;
    MudancaAmbiente mudanca;
};


// Textos por chave e idioma: textos { pt = { amanheceu = "Amanheceu" }, en = { ... } }. Falta no idioma: usa o pt.
struct Textos {
    Textos();  // ja vem com os textos dos menus da engine (pausado, continuar...); textos{} pode trocar
    std::string idioma = "pt";
    std::map<std::string, std::map<std::string, std::string>> por_idioma;
    // Texto da chave; se nao houver, a propria chave (assim rotulos escritos direto continuam valendo).
    std::string operator()(const std::string& chave) const;
    bool tem(const std::string& chave) const;
};

// Menu do comeco da partida: cada opcao manda um comando do "jogador 0" no passo 0 (ex.: "jogadores 1").
struct MenuInicial {
    bool existe = false;
    std::string titulo;                                       // chave de texto
    std::vector<std::pair<std::string, std::string>> opcoes;  // chave de texto, comando
};
