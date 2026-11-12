#pragma once
#include "fisica.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// Caminhos para quem anda sozinho (Recast & Detour). Unica porta de entrada para eles:
// nada fora de navegacao.cpp inclui cabecalhos do Recast ou do Detour.
// O mapa e feito uma vez, ao fim do carregamento da fase, so com os objetos parados.
struct ConfigNavegacao {
    bool ligada = false;
    double raio = 0.4;     // largura de quem anda (distancia minima das paredes)
    double altura = 1.0;   // altura minima livre
    double degrau = 0.5;   // maior degrau que sobe
    double tamanho = 30;   // o mapa cobre de -tamanho a +tamanho em x e z
    double celula = 0.2;   // detalhe do mapa (menor = mais preciso e mais lento para fazer)
};

// Caixa parada (meia = metade da aresta). Esfera parada entra como a caixa em volta dela.
struct CaixaFixa {
    Vetor centro;
    double meia = 0.5;
};

class Navegacao {
public:
    Navegacao();
    ~Navegacao();
    Navegacao(const Navegacao&) = delete;
    Navegacao& operator=(const Navegacao&) = delete;

    // Faz o mapa. Devolve vazio se deu certo, ou o motivo do erro.
    std::string construir(const std::vector<CaixaFixa>& caixas, const ConfigNavegacao& cfg);
    bool pronta() const;
    // Pontos de virada do caminho de 'de' ate 'para' (o primeiro e o proprio 'de'). Vazio: nao ha caminho.
    std::vector<Vetor> caminho(Vetor de, Vetor para) const;
    uint64_t impressao() const;  // resume os bytes do mapa (Windows e Linux precisam repetir)
    int poligonos() const;

private:
    struct Dados;
    std::unique_ptr<Dados> d;
};
