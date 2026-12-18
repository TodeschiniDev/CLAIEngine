// Relief maps (_N) bend the light on a flat surface, without changing its shape; shine maps (_R) reflect the sun;
// the general light depends on where the surface faces (sky above, ground below).
#include <array>
#include <cmath>

#include "image.h"
#include "meshes.h"
#include "support.h"
#include "terrain.h"
#include "raw_light.h"
#include "video.h"

Video& shared_test_video();  // test_graphics.cpp

namespace {

// A flat 4 m square on the ground, its texture once over it; 'relief' = a map of one color (r, g, b);
// 'rough' = a shine map of one gray (-1 = none); 'mirror': the camera where the sun's reflection is, mid-picture.
Image ground_photo(int relief_r, int relief_g, int relief_b, int rough = -1, bool mirror = false) {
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
    if (rough >= 0) {
        Image map;
        map.width = map.height = 2;
        for (int k = 0; k < 4; k++) map.rgba.insert(map.rgba.end(), {uint8_t(rough), uint8_t(rough), uint8_t(rough), 255});
        m.rough_map = video.upload_texture(map);
    }
    DrawItem d;
    d.mesh = video.upload(m);
    View v;
    v.distance = 5, v.tilt = 1.2f;
    if (mirror) v.tilt = 0.833f, v.yaw = -2.56f;  // eye toward the sun's direction mirrored on the ground
    return video.photo(64, 64, v, {d}, raw_light());
}

// The same square lit only by the general light (no sun), its normal pointing (nx, ny, nz): middle pixel's rgb.
std::array<int, 3> facing_photo(float nx, float ny, float nz, const float* ground = nullptr) {
    Video& video = shared_test_video();
    Mesh m;
    const float corners[4][2] = {{-2, -2}, {2, -2}, {2, 2}, {-2, 2}};
    for (const auto& c : corners) m.vertices.push_back(Vertex{{c[0], 0, c[1]}, {nx, ny, nz}});
    m.indices = {0, 2, 1, 0, 3, 2};
    DrawItem d;
    d.mesh = video.upload(m);
    View v;
    v.distance = 5, v.tilt = 1.2f;
    Lighting l = raw_light();
    l.sun = 0;
    if (ground) l.ground[0] = ground[0], l.ground[1] = ground[1], l.ground[2] = ground[2];
    const Image img = video.photo(64, 64, v, {d}, l);
    const uint8_t* p = &img.rgba[(32 * img.width + 32) * 4];
    return {p[0], p[1], p[2]};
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
    test("brilho: liso reflete o sol (clareia no reflexo), aspero quase nao; sem mapa igual a antes", [] {
        const int none = middle_green(ground_photo(-1, 0, 0, -1, true));
        const int smooth = middle_green(ground_photo(-1, 0, 0, 20, true)), rough = middle_green(ground_photo(-1, 0, 0, 255, true));
        check(smooth > none + 40, "liso " + std::to_string(smooth) + " sem mapa " + std::to_string(none));
        check(rough < none + 15, "aspero " + std::to_string(rough) + " sem mapa " + std::to_string(none));
    });
    test("luz do ceu: virado para cima mais claro e azulado, de lado no meio, para baixo mais escuro e cor de terra", [] {
        const auto up = facing_photo(0, 1, 0), side = facing_photo(1, 0, 0), down = facing_photo(0, -1, 0);
        const auto txt = [](const std::array<int, 3>& c) {
            return std::to_string(c[0]) + "," + std::to_string(c[1]) + "," + std::to_string(c[2]);
        };
        check(up[1] > side[1] + 5 && side[1] > down[1] + 5, "cima " + txt(up) + " lado " + txt(side) + " baixo " + txt(down));
        check(up[2] - up[0] > down[2] - down[0], "azul cima " + txt(up) + " baixo " + txt(down));
    });
    test("cor do chao em volta: grama, areia e mar pela altura; a luz de baixo puxa para ela", [] {
        TerrainConfig c;
        c.enabled = true, c.flat_radius = 500;
        float out[3];
        c.flat_height = 10, ground_color_around(c, 0, 0, 30, out);
        check(out[1] == c.color[1] && out[0] == c.color[0], "grama " + std::to_string(out[1]));
        c.flat_height = 1, ground_color_around(c, 0, 0, 30, out);
        check(out[0] == TERRAIN_SAND[0], "areia " + std::to_string(out[0]));
        c.flat_height = -3, ground_color_around(c, 0, 0, 30, out);
        check(out[2] == TERRAIN_SEA[2], "mar " + std::to_string(out[2]));
        const float grass[3] = {0.32f, 0.42f, 0.25f}, street[3] = {0.3f, 0.3f, 0.32f};
        const auto g = facing_photo(0, -1, 0, grass), a = facing_photo(0, -1, 0, street);
        check(g[1] - g[2] > a[1] - a[2] + 5, "verde por baixo " + std::to_string(g[1] - g[2]) + " rua " + std::to_string(a[1] - a[2]));
    });
    test("curvas de nivel: aparecem na ladeira, o chao plano fica igual", [] {
        auto photo = [&](float slant, bool lines) {
            const float at[3] = {0, 0, 0}, q[4] = {std::sin(slant / 2), 0, 0, std::cos(slant / 2)};
            DrawItem ground;
            Mat4 wide;
            wide.m[0] = wide.m[10] = 30, wide.m[5] = 0.01f;
            static const int sheet = shared_test_video().upload(cube());
            ground.mesh = sheet, ground.model = Mat4::object(at, q, 1) * wide, ground.contours = lines;
            View v;
            v.target[0] = v.target[1] = v.target[2] = 0, v.tilt = 1, v.distance = 25;
            return shared_test_video().photo(160, 100, v, {ground}, raw_light(), Overlay{}, {}).rgba;
        };
        check(photo(0.4f, true) != photo(0.4f, false), "ladeira sem linhas");
        check(photo(0, true) == photo(0, false), "linhas no plano");
    });
}
