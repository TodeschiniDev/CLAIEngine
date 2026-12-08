#include "text.h"
#include <cstdint>
#include <fstream>
#include <iterator>
#include <stdexcept>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"

namespace {

constexpr int FIRST_CHAR = 32, CHAR_COUNT = 224;  // Latin-1: espaco ate o y com trema

// Proxima letra do texto em UTF-8 (so ate 255; o resto vira '?').
int next(const std::string& s, size_t& i) {
    unsigned char c = static_cast<unsigned char>(s[i++]);
    if (c < 0x80) return c;
    int extra = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : 0;
    uint32_t cp = c & (0x3F >> extra);
    for (int k = 0; k < extra && i < s.size(); k++) cp = (cp << 6) | (static_cast<unsigned char>(s[i++]) & 0x3F);
    return cp <= 255 ? int(cp) : '?';
}

}  // namespace

void Font::load(const std::string& ttf_path) {
    std::ifstream f(ttf_path, std::ios::binary);
    if (!f) throw std::runtime_error("fonte nao encontrada: " + ttf_path);
    std::vector<unsigned char> ttf{std::istreambuf_iterator<char>(f), {}};
    std::vector<unsigned char> img(size_t(ATLAS_SIZE) * ATLAS_SIZE, 0);
    stbtt_bakedchar bc[CHAR_COUNT];
    if (stbtt_BakeFontBitmap(ttf.data(), 0, PIXELS, img.data(), ATLAS_SIZE, WHITE_STRIP, FIRST_CHAR, CHAR_COUNT, bc) <= 0)
        throw std::runtime_error("a fonte nao coube no atlas: " + ttf_path);
    for (size_t i = size_t(WHITE_STRIP) * ATLAS_SIZE; i < img.size(); i++) img[i] = 255;
    glyphs.clear();
    for (const stbtt_bakedchar& b : bc) glyphs.push_back({b.x0, b.y0, b.x1, b.y1, b.xoff, b.yoff, b.xadvance});
    atlas = std::move(img);
}

void Font::write(std::vector<Vertex>& out, const std::string& text, float x, float y, float size,
                     const float color[4]) const {
    if (!ready()) return;
    const float k = size / PIXELS, base = y + size * 0.8f;  // linha de base: 80% da altura
    for (size_t i = 0; i < text.size();) {
        int c = next(text, i);
        if (c < FIRST_CHAR) continue;
        const Glyph& l = glyphs[size_t(c - FIRST_CHAR)];
        float x0 = x + l.dx * k, y0 = base + l.dy * k, x1 = x0 + float(l.x1 - l.x0) * k, y1 = y0 + float(l.y1 - l.y0) * k;
        float u0 = float(l.x0) / ATLAS_SIZE, v0 = float(l.y0) / ATLAS_SIZE, u1 = float(l.x1) / ATLAS_SIZE, v1 = float(l.y1) / ATLAS_SIZE;
        Vertex a{x0, y0, u0, v0, {color[0], color[1], color[2], color[3]}}, b = a, c2 = a, d = a;
        b.x = x1, b.u = u1;
        c2.x = x1, c2.y = y1, c2.u = u1, c2.v = v1;
        d.y = y1, d.v = v1;
        out.insert(out.end(), {a, b, c2, a, c2, d});
        x += l.advance * k;
    }
}

void Font::add_rect(std::vector<Vertex>& out, float x, float y, float l, float a, const float color[4]) {
    const float u = 0.5f, v = (WHITE_STRIP + 4.0f) / ATLAS_SIZE;  // meio da faixa branca
    Vertex p{x, y, u, v, {color[0], color[1], color[2], color[3]}}, q = p, r = p, s = p;
    q.x = x + l;
    r.x = x + l, r.y = y + a;
    s.y = y + a;
    out.insert(out.end(), {p, q, r, p, r, s});
}

float Font::width(const std::string& text, float size) const {
    float w = 0;
    for (size_t i = 0; i < text.size();) {
        int c = next(text, i);
        if (c >= FIRST_CHAR && ready()) w += glyphs[size_t(c - FIRST_CHAR)].advance * size / PIXELS;
    }
    return w;
}
