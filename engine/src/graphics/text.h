#pragma once
#include <string>
#include <vector>

// Font (stb_truetype): characters 32-255 (Portuguese accents) drawn once into an atlas image.
// No GPU needed: only prepares each letter's rectangles, testable alone.
class Font {
public:
    static constexpr int ATLAS_SIZE = 512;          // atlas quadrado, 1 byte por pixel
    static constexpr float PIXELS = 32;       // letter height in the atlas
    static constexpr int WHITE_STRIP = 504;  // linhas daqui para baixo: branco (para barras)

    // Le o arquivo .ttf; erro vira excecao.
    void load(const std::string& ttf_path);
    bool ready() const { return !atlas.empty(); }
    const std::vector<unsigned char>& image() const { return atlas; }

    // Vertices: x, y (pixels da tela), u, v (no atlas), r, g, b, a. 6 por letra (dois triangulos).
    struct Vertex {
        float x, y, u, v, color[4];
    };
    // Appends the UTF-8 text with its top-left corner at x, y and the given height in pixels.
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
