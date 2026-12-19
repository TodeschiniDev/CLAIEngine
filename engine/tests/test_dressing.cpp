// What dresses the world without touching the match: grass on open ground, railings drawn as bars, textured blocks.
#include <algorithm>
#include <cmath>
#include <filesystem>

#include "drawer.h"
#include "image.h"
#include "support.h"
#include "video.h"

Video& shared_test_video();  // test_graphics.cpp

namespace {

void field(Game& j, const std::string& grass) {
    j.scripts.run_text("terrain { seed = 5, size = 512, chunk = 64, height = 10, load_radius = 80, trees = 0, rocks = 0, flat_radius = 60, flat_height = 10 }\n"
                       "environment { grass = " + grass + " }\narchetype { name = \"roof\" }\narchetype { name = \"rail\", rail = true }\n", "grass.lua", j.world);
    j.world.loading = false;
}

void put(Game& j, const std::string& kind, double hx, double hy, double hz, double up) {
    Object o;
    o.name = kind, o.archetype = kind, o.movable = false, o.half_x = hx, o.half_height = hy, o.half_z = hz, o.origin = {0, 10 + up, 0};
    add_object(j.world, o);
}

}  // namespace

void tests_dressing() {
    test("mato: no chao aberto, sempre nos mesmos lugares; nada sob uma peca; 0 = nenhum", [] {
        Video& video = shared_test_video();
        Game j;
        field(j, "0.8");
        Grass one, two, none;
        std::vector<DrawItem> a, b, c;
        one.add(video, j.world, 0, 0, true, a), two.add(video, j.world, 0, 0, true, b);
        check(a.size() > 300 && a.size() == b.size(), "tufos: " + std::to_string(a.size()) + " e " + std::to_string(b.size()));
        auto under = [](const std::vector<DrawItem>& s) {
            return std::count_if(s.begin(), s.end(), [](const DrawItem& d) { return std::fabs(d.model.m[12]) < 15 && std::fabs(d.model.m[14]) < 15; });
        };
        check(under(a) > 10, "sem mato no meio: " + std::to_string(under(a)));
        put(j, "roof", 15, 0.2, 15, 4);
        Grass roofed;
        b.clear(), roofed.add(video, j.world, 0, 0, true, b);
        check(under(b) == 0 && b.size() > 100, "mato sob o telhado: " + std::to_string(under(b)));
        j.world.environment.grass.value = 0;
        none.add(video, j.world, 0, 0, true, c);
        check(c.empty(), "mato com 0");
    });
    test("corrimao: desenhado em postes e barras dentro da caixa, colide inteiro, a vista passa", [] {
        Video& video = shared_test_video();
        Game j;
        field(j, "0");
        put(j, "rail", 2, 0.5, 0.05, 0.5);
        Drawer drawer(video, "");
        const Object& o = j.world.state.objects.back();
        int parts = 0;
        for (const DrawItem& d : drawer.scene(video, j.world))
            if (d.object == 0) {
                parts++;
                for (int k = 0; k < 3; k++) {
                    const float half = std::fabs(d.model.m[k * 5]), whole[3] = {2, 0.5f, 0.05f}, middle[3] = {0, 10.5f, 0};
                    check(std::fabs(d.model.m[12 + k] - middle[k]) + half < whole[k] + 0.02f, "sai da caixa");
                }
            }
        check(parts == 7, "partes: " + std::to_string(parts));  // 4 posts, 3 bars
        check(j.world.glass_body[o.body] == 1, "a vista nao passa");
        check(j.world.physics.raycast({0.3, 10.2, -2}, {0.3, 10.2, 2}) >= 0, "nao colide");
    });
    test("bloco com textura: do tamanho real em qualquer bloco; sem a imagem, fica o concreto de sempre", [] {
        Video& video = shared_test_video();
        const std::string folder = (std::filesystem::temp_directory_path() / "claie_block_texture").string();
        std::filesystem::create_directories(folder);
        Image half;  // left half white, right half black
        half.width = 8, half.height = 8;
        for (int i = 0; i < 64; i++) half.rgba.insert(half.rgba.end(), {uint8_t(i % 8 < 4 ? 255 : 0), uint8_t(i % 8 < 4 ? 255 : 0), uint8_t(i % 8 < 4 ? 255 : 0), 255});
        save_png(folder + "/half.png", half);
        Game j;
        j.scripts.run_text("archetype { name = \"skin\", texture = \"half.png\", tile = 2 }\narchetype { name = \"lost\", texture = \"no.png\" }", "skin.lua", j.world);
        j.world.loading = false;
        ModelCache models(folder);
        check(models.block_for(video, j.world, "skin") >= 0 && models.block_for(video, j.world, "lost") == -1, "a imagem nao foi achada");
        DrawItem d;
        d.mesh = models.block_for(video, j.world, "skin");
        const float at[3] = {0, 0, 0}, none[4] = {0, 0, 0, 1};
        d.model = Mat4::object(at, none, 4);  // 8 m wide: 4 repetitions, so 8 changes along the top
        View v;
        v.distance = 12, v.tilt = 1.55f;
        const Image p = video.photo(128, 128, v, {d}, Lighting{});
        int changes = 0;
        for (int x = 1; x < 128; x++) {
            auto bright = [&](int i) { return p.rgba[size_t((64 * 128 + i) * 4)] > 90; };
            auto inside = [&](int i) { return i > 30 && i < 98; };
            changes += inside(x) && bright(x) != bright(x - 1);
        }
        check(changes >= 3 && changes <= 9, "listras: " + std::to_string(changes));
    });
}
