// Relief maps (_N): they bend the light on a flat surface, without changing its shape.
#include "image.h"
#include "support.h"
#include "video.h"

Video& shared_test_video();  // test_graphics.cpp

namespace {

// A flat 4 m square on the ground, its texture once over it; 'relief' = a map of one color (r, g, b).
Image ground_photo(int relief_r, int relief_g, int relief_b) {
    Video& video = shared_test_video();
    Mesh m;
    const float corners[4][2] = {{-2, -2}, {2, -2}, {2, 2}, {-2, 2}};
    for (const auto& c : corners) {
        Vertex v{{c[0], 0, c[1]}, {0, 1, 0}};
        v.uv[0] = (c[0] + 2) / 4, v.uv[1] = (c[1] + 2) / 4;
        m.vertices.push_back(v);
    }
    m.indices = {0, 2, 1, 0, 3, 2};
    if (relief_r >= 0) {
        Image map;
        map.width = map.height = 2;
        for (int k = 0; k < 4; k++) map.rgba.insert(map.rgba.end(), {uint8_t(relief_r), uint8_t(relief_g), uint8_t(relief_b), 255});
        m.normal_map = video.upload_texture(map);
    }
    DrawItem d;
    d.mesh = video.upload(m);
    View v;
    v.distance = 5, v.tilt = 1.2f;
    return video.photo(64, 64, v, {d}, Lighting{});
}

int middle_green(const Image& img) { return img.rgba[(32 * img.width + 32) * 4 + 1]; }

}  // namespace

void tests_relief() {
    test("relevo: mapa liso nao muda nada; inclinado para o sol clareia, contra o sol escurece (vermelho e verde)", [] {
        const int none = middle_green(ground_photo(-1, 0, 0)), flat = middle_green(ground_photo(128, 128, 255));
        const int toward = middle_green(ground_photo(200, 128, 230)), away = middle_green(ground_photo(56, 128, 230));
        check(std::abs(none - flat) <= 2, "liso " + std::to_string(flat) + " sem mapa " + std::to_string(none));
        check(toward > none + 5 && away < none - 5,
              "sem " + std::to_string(none) + " para o sol " + std::to_string(toward) + " contra " + std::to_string(away));
        // Green up the image = toward -v = -z here; the sun is toward +z: darker. (OpenGL maps: green up.)
        const int up = middle_green(ground_photo(128, 200, 230));
        check(up < none - 5, "verde para cima da imagem " + std::to_string(up) + " sem " + std::to_string(none));
    });
}
