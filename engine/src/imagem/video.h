#pragma once
#include "foto.h"
#include "malhas.h"
#include "matriz.h"
#include "texto.h"
#include <memory>
#include <string>
#include <vector>

// Um objeto a desenhar: qual malha, onde (matriz) e de que cor.
struct Desenho {
    int malha = 0;
    Mat4 modelo;
    float cor[3] = {1, 1, 1};
    float brilho = 0;  // 0 = so reflete a luz; 1 = brilha sozinho (lampada, lanterna)
};

// Luz da cena num quadro (ja em posicoes do mundo). Padrao: dia claro, sem nevoa (como antes).
struct Iluminacao {
    float ceu[3] = {0.55f, 0.7f, 0.85f};
    float luz_geral = 0.35f, sol = 0.65f;
    float nevoa[3] = {0.55f, 0.7f, 0.85f};
    float nevoa_inicio = 0, nevoa_fim = 0;  // fim <= inicio: sem nevoa
    struct Ponto {
        float pos[3], alcance, cor[3], intensidade;
        float borda = 0;  // 0 = esmaece aos poucos; ex. 0.2 = forte ate os ultimos 20% do alcance
    };
    Ponto pontos[8];
    int n_pontos = 0;
    bool tem_farol = false;
    float farol_pos[3] = {0, 0, 0}, farol_dir[3] = {1, 0, 0}, farol_cos = 0.9f, farol_alcance = 30;
    float farol_cor[3] = {1, 1, 1}, farol_intensidade = 0;
};

// Desenho por cima da cena (texto e barras), em pixels a partir do canto de cima a esquerda.
struct Tela {
    struct Texto {
        float x = 0, y = 0, tamanho = 20, cor[4] = {1, 1, 1, 1};
        std::string texto;  // UTF-8
    };
    struct Retangulo {
        float x = 0, y = 0, l = 0, a = 0, cor[4] = {1, 1, 1, 1};
    };
    std::vector<Retangulo> retangulos;  // desenhados antes dos textos
    std::vector<Texto> textos;
    bool vazia() const { return retangulos.empty() && textos.empty(); }
};

// Um jogador: direcoes seguradas e pulo apertado neste quadro.
struct ControleJogador {
    bool frente = false, tras = false, esquerda = false, direita = false;
    bool pular = false;
    bool acao = false;  // pegar, soltar, usar (vale um passo, como o pulo)
};

// Teclado, mouse e controle desde o ultimo quadro.
// Jogador 1: WASD + Espaco, F age. Jogador 2: controle (alavanca esquerda + A, X/quadrado age) ou setas + Enter, Shift direito age.
struct Controles {
    ControleJogador jogador[2];
    bool controle_ligado = false;
    bool fechar = false;
    bool girar_esq = false, girar_dir = false;                // Q, E (seguradas)
    float girar = 0;                                          // alavanca direita do controle (-1 a 1)
    std::string aviso;                                        // ex.: controle conectado (para o dono ver)
    bool pausar = false, recomecar = false, foto = false;     // P/Esc/Start, R, F12 (apertadas)
    bool menu_cima = false, menu_baixo = false, confirmar = false;  // setas/W/S/direcional; Enter/Espaco/A
    float roda = 0;                                           // roda do mouse
};

// Unica porta para o SDL3/SDL_GPU (so video.cpp, tela_gpu.cpp, video_interno.h e entrada.cpp incluem o SDL).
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
    // Shaders da tela (tela.vert/frag) e a fonte: sem isto, a Tela nao e desenhada.
    void carregar_tela(const std::string& vert_spv, const std::string& frag_spv, const std::string& fonte_ttf);
    const Fonte& fonte() const;

    Imagem foto(int largura, int altura, const Vista& v, const std::vector<Desenho>& cena,
                const Iluminacao& luz = Iluminacao{}, const Tela& tela = Tela{});
    void abrir_janela(int largura, int altura, const std::string& titulo);
    void tamanho_janela(int& largura, int& altura) const;  // em pixels
    void quadro(const Vista& v, const std::vector<Desenho>& cena, const Iluminacao& luz = Iluminacao{},
                const Tela& tela = Tela{});
    Controles controles();

private:
    struct Dados;
    std::unique_ptr<Dados> d;
};
