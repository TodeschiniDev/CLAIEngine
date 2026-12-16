#include "image.h"
#include <cstdlib>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_BMP   // pictures copied in Windows
#define STBI_ONLY_JPEG  // textures of the owner's models
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

bool save_png(const std::string& path, const Image& img) {
    return stbi_write_png(path.c_str(), img.width, img.height, 4, img.rgba.data(), img.width * 4) != 0;
}

Image read_image(const void* data, size_t size) {
    Image img;
    int channels = 0;
    unsigned char* d = stbi_load_from_memory(static_cast<const unsigned char*>(data), int(size), &img.width, &img.height, &channels, 4);
    if (!d) return {};
    img.rgba.assign(d, d + size_t(img.width) * img.height * 4);
    stbi_image_free(d);
    return img;
}

Image read_png(const std::string& path) {
    Image img;
    int channels = 0;
    unsigned char* d = stbi_load(path.c_str(), &img.width, &img.height, &channels, 4);
    if (!d) return {};
    img.rgba.assign(d, d + size_t(img.width) * img.height * 4);
    stbi_image_free(d);
    return img;
}

ImageDiff compare(const Image& a, const Image& b, int tolerance) {
    ImageDiff r;
    if (a.width != b.width || a.height != b.height || a.rgba.size() != b.rgba.size()) {
        r.pixels = a.width * a.height > 0 ? a.width * a.height : 1;
        r.largest = 255;
        return r;
    }
    r.mask = a;
    for (size_t p = 0; p < a.rgba.size(); p += 4) {
        int largest = 0;
        for (int c = 0; c < 3; c++) {
            int d = std::abs(int(a.rgba[p + c]) - int(b.rgba[p + c]));
            if (d > largest) largest = d;
        }
        if (largest > r.largest) r.largest = largest;
        bool differs = largest > tolerance;
        if (differs) r.pixels++;
        uint8_t v = differs ? 255 : uint8_t(a.rgba[p] / 4);  // fundo escuro com a imagem apagada
        r.mask.rgba[p] = v, r.mask.rgba[p + 1] = differs ? 255 : v, r.mask.rgba[p + 2] = differs ? 255 : v;
        r.mask.rgba[p + 3] = 255;
    }
    return r;
}

uint64_t fingerprint(const Image& img) {
    uint64_t h = 1469598103934665603ull;
    for (uint8_t b : img.rgba) h = (h ^ b) * 1099511628211ull;
    return h;
}
