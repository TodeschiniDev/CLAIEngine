#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct Vertice {
    float pos[3];
    float normal[3];
    float cor[3];
};

struct Malha {
    std::vector<Vertice> vertices;
    std::vector<uint32_t> indices;  // triangulos
};

// Le um glTF 2.0 (cgltf). Junta todas as malhas da cena ja na posicao do mundo.
// Cor: COLOR_0, ou a cor base do material, ou branco. Erros explicam o que falta.
Malha carregar_gltf(const std::string& caminho);
