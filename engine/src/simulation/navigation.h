#pragma once
#include "physics.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// Caminhos para quem anda sozinho (Recast & Detour). Unica porta de entrada para eles:
// nada fora de navigation.cpp inclui cabecalhos do Recast ou do Detour.
// O mapa e feito uma vez, ao fim do carregamento da fase, so com os objetos parados.
struct NavConfig {
    bool enabled = false;
    double radius = 0.4;     // largura de quem anda (distancia minima das paredes)
    double height = 1.0;   // altura minima livre
    double step_height = 0.5;   // maior degrau que sobe
    double size = 30;   // the map covers x - size to x + size and z - size to z + size
    double x = 0, z = 0;  // the middle of the map
    double cell = 0.2;   // detalhe do mapa (menor = mais preciso e mais lento para fazer)
};

class Navigation {
public:
    Navigation();
    ~Navigation();
    Navigation(const Navigation&) = delete;
    Navigation& operator=(const Navigation&) = delete;

    // Makes the map from triangles (x, y, z per point; 3 point numbers per triangle). "" = done, else why not.
    std::string build(const std::vector<float>& v, const std::vector<int>& t, const NavConfig& cfg);
    bool ready() const;
    // Pontos de virada do caminho de 'de' ate 'para' (o primeiro e o proprio 'de'). Vazio: nao ha caminho.
    std::vector<Vector3> path(Vector3 from, Vector3 to) const;
    uint64_t fingerprint() const;  // resume os bytes do mapa (Windows e Linux precisam repetir)
    int polygons() const;

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};
