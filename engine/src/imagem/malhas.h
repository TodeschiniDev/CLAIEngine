#pragma once
#include <cmath>
#include <cstdint>
#include <vector>

struct Vertice {
    float pos[3];
    float normal[3];
};

struct Malha {
    std::vector<Vertice> vertices;
    std::vector<uint32_t> indices;
};

// Cubo de meia aresta 1 (de -1 a 1), uma normal por face.
inline Malha cubo() {
    Malha m;
    const float n[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (auto& f : n) {
        int eixo = f[0] ? 0 : f[1] ? 1 : 2, a = (eixo + 1) % 3, b = (eixo + 2) % 3;
        uint32_t base = uint32_t(m.vertices.size());
        const float cantos[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
        for (auto& c : cantos) {
            Vertice v{};
            v.pos[eixo] = f[eixo], v.pos[a] = c[0], v.pos[b] = c[1];
            v.normal[0] = f[0], v.normal[1] = f[1], v.normal[2] = f[2];
            m.vertices.push_back(v);
        }
        for (uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u}) m.indices.push_back(base + i);
    }
    return m;
}

// Esfera de raio 1, em faixas (latitude) e gomos (longitude).
inline Malha esfera(int faixas = 12, int gomos = 18) {
    Malha m;
    const float pi = 3.14159265f;
    for (int i = 0; i <= faixas; i++) {
        float lat = pi * i / faixas;
        for (int k = 0; k <= gomos; k++) {
            float lon = 2 * pi * k / gomos;
            Vertice v;
            v.normal[0] = std::sin(lat) * std::cos(lon), v.normal[1] = std::cos(lat), v.normal[2] = std::sin(lat) * std::sin(lon);
            for (int c = 0; c < 3; c++) v.pos[c] = v.normal[c];
            m.vertices.push_back(v);
        }
    }
    for (int i = 0; i < faixas; i++)
        for (int k = 0; k < gomos; k++) {
            uint32_t a = uint32_t(i * (gomos + 1) + k), b = a + uint32_t(gomos + 1);
            for (uint32_t x : {a, b, a + 1, a + 1, b, b + 1}) m.indices.push_back(x);
        }
    return m;
}
