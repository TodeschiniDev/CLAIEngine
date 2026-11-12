#include "texto.h"
#include <cstdint>
#include <fstream>
#include <iterator>
#include <stdexcept>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"

namespace {

constexpr int PRIMEIRA = 32, QUANTAS = 224;  // Latin-1: espaco ate o y com trema

// Proxima letra do texto em UTF-8 (so ate 255; o resto vira '?').
int proxima(const std::string& s, size_t& i) {
    unsigned char c = static_cast<unsigned char>(s[i++]);
    if (c < 0x80) return c;
    int extra = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : 0;
    uint32_t cp = c & (0x3F >> extra);
    for (int k = 0; k < extra && i < s.size(); k++) cp = (cp << 6) | (static_cast<unsigned char>(s[i++]) & 0x3F);
    return cp <= 255 ? int(cp) : '?';
}

}  // namespace

void Fonte::carregar(const std::string& caminho_ttf) {
    std::ifstream f(caminho_ttf, std::ios::binary);
    if (!f) throw std::runtime_error("fonte nao encontrada: " + caminho_ttf);
    std::vector<unsigned char> ttf{std::istreambuf_iterator<char>(f), {}};
    std::vector<unsigned char> img(size_t(LADO) * LADO, 0);
    stbtt_bakedchar bc[QUANTAS];
    if (stbtt_BakeFontBitmap(ttf.data(), 0, PIXELS, img.data(), LADO, FAIXA_BRANCA, PRIMEIRA, QUANTAS, bc) <= 0)
        throw std::runtime_error("a fonte nao coube no atlas: " + caminho_ttf);
    for (size_t i = size_t(FAIXA_BRANCA) * LADO; i < img.size(); i++) img[i] = 255;
    letras.clear();
    for (const stbtt_bakedchar& b : bc) letras.push_back({b.x0, b.y0, b.x1, b.y1, b.xoff, b.yoff, b.xadvance});
    atlas = std::move(img);
}

void Fonte::escrever(std::vector<Vertice>& saida, const std::string& texto, float x, float y, float tamanho,
                     const float cor[4]) const {
    if (!pronta()) return;
    const float k = tamanho / PIXELS, base = y + tamanho * 0.8f;  // linha de base: 80% da altura
    for (size_t i = 0; i < texto.size();) {
        int c = proxima(texto, i);
        if (c < PRIMEIRA) continue;
        const Letra& l = letras[size_t(c - PRIMEIRA)];
        float x0 = x + l.dx * k, y0 = base + l.dy * k, x1 = x0 + float(l.x1 - l.x0) * k, y1 = y0 + float(l.y1 - l.y0) * k;
        float u0 = float(l.x0) / LADO, v0 = float(l.y0) / LADO, u1 = float(l.x1) / LADO, v1 = float(l.y1) / LADO;
        Vertice a{x0, y0, u0, v0, {cor[0], cor[1], cor[2], cor[3]}}, b = a, c2 = a, d = a;
        b.x = x1, b.u = u1;
        c2.x = x1, c2.y = y1, c2.u = u1, c2.v = v1;
        d.y = y1, d.v = v1;
        saida.insert(saida.end(), {a, b, c2, a, c2, d});
        x += l.avanco * k;
    }
}

void Fonte::retangulo(std::vector<Vertice>& saida, float x, float y, float l, float a, const float cor[4]) {
    const float u = 0.5f, v = (FAIXA_BRANCA + 4.0f) / LADO;  // meio da faixa branca
    Vertice p{x, y, u, v, {cor[0], cor[1], cor[2], cor[3]}}, q = p, r = p, s = p;
    q.x = x + l;
    r.x = x + l, r.y = y + a;
    s.y = y + a;
    saida.insert(saida.end(), {p, q, r, p, r, s});
}

float Fonte::largura(const std::string& texto, float tamanho) const {
    float w = 0;
    for (size_t i = 0; i < texto.size();) {
        int c = proxima(texto, i);
        if (c >= PRIMEIRA && pronta()) w += letras[size_t(c - PRIMEIRA)].avanco * tamanho / PIXELS;
    }
    return w;
}
