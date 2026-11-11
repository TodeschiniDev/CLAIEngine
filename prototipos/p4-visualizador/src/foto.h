#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Imagem RGBA 8 bits por canal, linha por linha de cima para baixo.
struct Imagem {
    int largura = 0, altura = 0;
    std::vector<uint8_t> rgba;
};

bool salvar_png(const std::string& caminho, const Imagem& img);
Imagem ler_png(const std::string& caminho);  // vazia se nao der para ler

// Pixels em que algum canal difere mais que 'tolerancia' (0 a 255). Tamanhos diferentes: todos.
struct Diferenca {
    int pixels = 0;      // quantos passam da tolerancia
    int maior = 0;       // maior diferenca de canal encontrada
    Imagem mapa;         // branco onde difere (para o Claude olhar so a falha)
};
Diferenca comparar(const Imagem& a, const Imagem& b, int tolerancia);
uint64_t impressao(const Imagem& img);
