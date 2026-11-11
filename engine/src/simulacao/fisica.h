#pragma once
#include <cstdint>
#include <memory>
#include <string>

struct Vetor {
    double x = 0, y = 0, z = 0;
};

enum class Forma { caixa, esfera };

// Fisica 3D (Jolt, modo deterministico entre plataformas). Unica porta de entrada para o Jolt:
// nada fora de fisica.cpp inclui cabecalhos do Jolt.
class Fisica {
public:
    Fisica();
    ~Fisica();
    Fisica(const Fisica&) = delete;
    Fisica& operator=(const Fisica&) = delete;

    // tamanho = metade da aresta (caixa) ou raio (esfera). 'indice' (0 a 4095) e escolhido pela engine
    // (faz parte do estado), nao pelo Jolt: assim restaurar uma foto recria os mesmos corpos.
    uint32_t criar(Forma f, double tamanho, Vetor pos, bool movel, uint32_t indice);
    void remover(uint32_t corpo);
    void reiniciar();  // apaga todos os corpos e recomeca a fisica do zero
    static constexpr uint32_t MAX_CORPOS = 4096;
    void passo(double segundos);

    Vetor posicao(uint32_t corpo) const;
    Vetor velocidade(uint32_t corpo) const;
    void rotacao(uint32_t corpo, float quaternio[4]) const;  // x, y, z, w
    void impulso(uint32_t corpo, Vetor mudanca_de_velocidade);
    void posicionar(uint32_t corpo, Vetor pos);  // leva para pos, parado e de pe
    bool apoiado(uint32_t corpo, double meia_altura) const;  // ha algo logo abaixo?
    bool dormindo(uint32_t corpo) const;

    // Estado inteiro da fisica em bytes (para salvar, voltar no tempo e comparar partidas).
    std::string salvar() const;
    bool restaurar(const std::string& bytes);

private:
    struct Dados;
    std::unique_ptr<Dados> d;
};
