#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Imagem RGBA 8 bits por canal, linha por linha de cima para baixo.
struct Image {
    int width = 0, height = 0;
    std::vector<uint8_t> rgba;
};

bool save_png(const std::string& path, const Image& img);
Image read_png(const std::string& path);  // PNG or JPG; vazia se nao der para ler

// Pixels em que algum canal difere mais que 'tolerancia' (0 a 255). Tamanhos diferentes: todos.
struct ImageDiff {
    int pixels = 0;      // quantos passam da tolerancia
    int largest = 0;       // maior diferenca de canal encontrada
    Image mask;         // branco onde difere (para o Claude olhar so a falha)
};
ImageDiff compare(const Image& a, const Image& b, int tolerance);
uint64_t fingerprint(const Image& img);
