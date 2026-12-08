#pragma once
#include <string>
#include <vector>

// Fonte de letra (stb_truetype): as letras de 32 a 255 (portugues com acentos) desenhadas uma vez numa
// imagem (atlas). Sem placa de video: so prepara os retangulos de cada letra, testavel sozinho.
class Font {
public:
    static constexpr int ATLAS_SIZE = 512;          // atlas quadrado, 1 byte por pixel
    static constexpr float PIXELS = 32;       // altura com que as letras sao desenhadas no atlas
    static constexpr int WHITE_STRIP = 504;  // linhas daqui para baixo: branco (para barras)

    // Le o arquivo .ttf; erro vira excecao.
    void load(const std::string& ttf_path);
    bool ready() const { return !atlas.empty(); }
    const std::vector<unsigned char>& image() const { return atlas; }

    // Vertices: x, y (pixels da tela), u, v (no atlas), r, g, b, a. 6 por letra (dois triangulos).
    struct Vertex {
        float x, y, u, v, color[4];
    };
    // Acrescenta o texto (UTF-8) com o canto de cima a esquerda em x, y e altura 'tamanho' em pixels.
    void write(std::vector<Vertex>& out, const std::string& text, float x, float y, float size,
                  const float color[4]) const;
    // Retangulo solido (usa a faixa branca do atlas).
    static void add_rect(std::vector<Vertex>& out, float x, float y, float l, float a, const float color[4]);
    float width(const std::string& text, float size) const;

private:
    std::vector<unsigned char> atlas;
    struct Glyph {
        unsigned short x0, y0, x1, y1;
        float dx, dy, advance;
    };
    std::vector<Glyph> glyphs;  // de 32 a 255
};
