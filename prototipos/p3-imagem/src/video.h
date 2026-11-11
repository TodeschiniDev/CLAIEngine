#pragma once
#include "foto.h"
#include "matriz.h"
#include "modelo.h"
#include <memory>
#include <string>

// Unica porta para o SDL3/SDL_GPU (nada fora de video.cpp inclui o SDL).
// Modo teste: placa simulada (lavapipe), sem janela: foto igual em qualquer computador.
// Modo janela: placa de verdade, para o dono ver.
class Video {
public:
    enum class Modo { teste, janela };
    explicit Video(Modo modo);  // lanca erro que explica (ex.: lavapipe nao encontrado)
    ~Video();
    Video(const Video&) = delete;
    Video& operator=(const Video&) = delete;

    std::string placa() const;
    void carregar_shaders(const std::string& vert_spv, const std::string& frag_spv);
    void enviar(const Malha& m);
    Imagem foto(int largura, int altura, const Camera& c);

    // Janela (modo janela). quadro() devolve false quando o dono fecha a janela.
    void abrir_janela(int largura, int altura, const std::string& titulo);
    bool quadro(const Camera& c);
    bool tecla_foto();  // F12 apertada desde o ultimo quadro

private:
    struct Dados;
    std::unique_ptr<Dados> d;
};
