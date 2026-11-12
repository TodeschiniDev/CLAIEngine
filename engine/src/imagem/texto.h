#pragma once
#include <string>
#include <vector>

// Fonte de letra (stb_truetype): as letras de 32 a 255 (portugues com acentos) desenhadas uma vez numa
// imagem (atlas). Sem placa de video: so prepara os retangulos de cada letra, testavel sozinho.
class Fonte {
public:
    static constexpr int LADO = 512;          // atlas quadrado, 1 byte por pixel
    static constexpr float PIXELS = 32;       // altura com que as letras sao desenhadas no atlas
    static constexpr int FAIXA_BRANCA = 504;  // linhas daqui para baixo: branco (para barras)

    // Le o arquivo .ttf; erro vira excecao.
    void carregar(const std::string& caminho_ttf);
    bool pronta() const { return !atlas.empty(); }
    const std::vector<unsigned char>& imagem() const { return atlas; }

    // Vertices: x, y (pixels da tela), u, v (no atlas), r, g, b, a. 6 por letra (dois triangulos).
    struct Vertice {
        float x, y, u, v, cor[4];
    };
    // Acrescenta o texto (UTF-8) com o canto de cima a esquerda em x, y e altura 'tamanho' em pixels.
    void escrever(std::vector<Vertice>& saida, const std::string& texto, float x, float y, float tamanho,
                  const float cor[4]) const;
    // Retangulo solido (usa a faixa branca do atlas).
    static void retangulo(std::vector<Vertice>& saida, float x, float y, float l, float a, const float cor[4]);
    float largura(const std::string& texto, float tamanho) const;

private:
    std::vector<unsigned char> atlas;
    struct Letra {
        unsigned short x0, y0, x1, y1;
        float dx, dy, avanco;
    };
    std::vector<Letra> letras;  // de 32 a 255
};
