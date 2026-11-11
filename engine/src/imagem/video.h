#pragma once
#include "foto.h"
#include "malhas.h"
#include "matriz.h"
#include <memory>
#include <string>
#include <vector>

// Um objeto a desenhar: qual malha, onde (matriz) e de que cor.
struct Desenho {
    int malha = 0;
    Mat4 modelo;
    float cor[3] = {1, 1, 1};
};

// Teclado e mouse desde o ultimo quadro.
struct Controles {
    bool fechar = false;
    bool frente = false, tras = false, esquerda = false, direita = false;  // WASD (seguradas)
    bool girar_esq = false, girar_dir = false;                             // Q, E (seguradas)
    bool pular = false, pausar = false, recomecar = false, foto = false;   // Espaco, P, R, F12 (apertadas)
    float roda = 0;                                                        // roda do mouse
};

// Unica porta para o SDL3/SDL_GPU (nada fora de video.cpp inclui o SDL).
// Modo teste: placa simulada (lavapipe), sem janela. Modo janela: placa de verdade.
class Video {
public:
    enum class Modo { teste, janela };
    explicit Video(Modo modo);
    ~Video();
    Video(const Video&) = delete;
    Video& operator=(const Video&) = delete;

    std::string placa() const;
    void carregar_shaders(const std::string& vert_spv, const std::string& frag_spv);
    int enviar(const Malha& m);  // devolve o numero da malha

    Imagem foto(int largura, int altura, const Vista& v, const std::vector<Desenho>& cena);
    void abrir_janela(int largura, int altura, const std::string& titulo);
    void quadro(const Vista& v, const std::vector<Desenho>& cena);
    Controles controles();

private:
    struct Dados;
    std::unique_ptr<Dados> d;
};
