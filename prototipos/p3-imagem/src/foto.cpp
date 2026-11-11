#include "foto.h"
#include <cstdlib>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

bool salvar_png(const std::string& caminho, const Imagem& img) {
    return stbi_write_png(caminho.c_str(), img.largura, img.altura, 4, img.rgba.data(), img.largura * 4) != 0;
}

Imagem ler_png(const std::string& caminho) {
    Imagem img;
    int canais = 0;
    unsigned char* d = stbi_load(caminho.c_str(), &img.largura, &img.altura, &canais, 4);
    if (!d) return {};
    img.rgba.assign(d, d + size_t(img.largura) * img.altura * 4);
    stbi_image_free(d);
    return img;
}

Diferenca comparar(const Imagem& a, const Imagem& b, int tolerancia) {
    Diferenca r;
    if (a.largura != b.largura || a.altura != b.altura || a.rgba.size() != b.rgba.size()) {
        r.pixels = a.largura * a.altura > 0 ? a.largura * a.altura : 1;
        r.maior = 255;
        return r;
    }
    r.mapa = a;
    for (size_t p = 0; p < a.rgba.size(); p += 4) {
        int maior = 0;
        for (int c = 0; c < 3; c++) {
            int d = std::abs(int(a.rgba[p + c]) - int(b.rgba[p + c]));
            if (d > maior) maior = d;
        }
        if (maior > r.maior) r.maior = maior;
        bool difere = maior > tolerancia;
        if (difere) r.pixels++;
        uint8_t v = difere ? 255 : uint8_t(a.rgba[p] / 4);  // fundo escuro com a imagem apagada
        r.mapa.rgba[p] = v, r.mapa.rgba[p + 1] = difere ? 255 : v, r.mapa.rgba[p + 2] = difere ? 255 : v;
        r.mapa.rgba[p + 3] = 255;
    }
    return r;
}

uint64_t impressao(const Imagem& img) {
    uint64_t h = 1469598103934665603ull;
    for (uint8_t b : img.rgba) h = (h ^ b) * 1099511628211ull;
    return h;
}
