// Testes de imagem: cena, fotos de teste (placa simulada), controles.
#include "raw_light.h"
#include "support.h"
#include "scene.h"
#include "terrain_draw.h"
#include <cmath>
#include <filesystem>
#include <fstream>

namespace {

const int CHANNEL_TOLERANCE = 2;          // mesma margem do prototipo 3 (medido: 0)
const double PIXEL_TOLERANCE = 0.005;

std::unique_ptr<Game> match() {
    std::string error;
    auto j = new_match(CLAI_TEST_DATA, error);
    check(j != nullptr, error);
    return j;
}

struct Camera {
    Video video{Video::Mode::test};
    SceneMeshes meshes;
    Camera() {
        video.load_shaders(CLAI_SHADERS_BIN "/scene.vert.spv", CLAI_SHADERS_BIN "/scene.frag.spv");
        meshes.cube = video.upload(cube());
        meshes.sphere = video.upload(sphere());
        meshes.capsule = video.upload(capsule());
        video.load_overlay(CLAI_SHADERS_BIN "/overlay.vert.spv", CLAI_SHADERS_BIN "/overlay.frag.spv", CLAI_FONT);
        video.load_skinned_shaders(CLAI_SHADERS_BIN "/skinned.vert.spv", CLAI_SHADERS_BIN "/skinned.frag.spv");
    }
};
Camera& camera() {
    static Camera c;
    return c;
}

// Test night: dark, fog, a light on a sphere and a turning beacon.
const char* NIGHT = R"(
environment { sky = { 0.02, 0.03, 0.06 }, fog_start = 6, fog_end = 28, ambient = 0.06, sun = 0.04 }
ground { color = { 0.1, 0.14, 0.2 } }
box { name = "torre", y = 2, size = 1, fixed = true, color = { 0.8, 0.8, 0.75 } }
sphere { name = "lanterna", x = -3, y = 0.4, z = 2, radius = 0.4, color = { 0.9, 0.7, 0.3 } }
box { name = "c1", x = 4, y = 0.5, z = 1, color = { 0.6, 0.5, 0.4 } }
box { name = "c2", x = -2, y = 0.5, z = -4, color = { 0.6, 0.5, 0.4 } }
light { object = "lanterna", range = 5, intensity = 1.5 }
beacon { y = 3.2, range = 30, intensity = 3, spin = 0.8 }
)";

// Panel with accents over the night: the tank is hidden under the ground.
const char* PANEL = R"(
box { name = "tanque", y = -5, fixed = true, values = { oleo = 60 } }
panel { object = "tanque", value = "oleo", label = "Óleo do farol", max = 100 }
)";

// Terrain seen from above a hill: ground chunks, sea, trees and rocks (scene 3).
const char* TERRAIN = R"(
environment { fog_start = 60, fog_end = 260 }
terrain { seed = 11, size = 1024, chunk = 64, height = 40, load_radius = 200, trees = 10, rocks = 5 }
)";

// Skinned test bar (scene 4): a box 2 m tall on 2 bones (bottom face on bone 0, top face on bone 1) with a
// checker texture. Bone 1 bends the top around the middle of the bar by 'bend' radians.
SkinnedItem skinned_bar(float bend) {
    struct Bar {
        int mesh = -1, texture = -1;
    };
    static Bar bar;
    if (bar.mesh < 0) {
        Mesh box = cube();
        std::vector<SkinnedVertex> vs;
        for (size_t i = 0; i < box.vertices.size(); i++) {
            const Vertex& v = box.vertices[i];
            SkinnedVertex s{};
            s.pos[0] = v.pos[0] * 0.3f, s.pos[1] = v.pos[1] + 1, s.pos[2] = v.pos[2] * 0.3f;
            for (int c = 0; c < 3; c++) s.normal[c] = v.normal[c];
            const float corners[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
            s.uv[0] = corners[i % 4][0], s.uv[1] = corners[i % 4][1];
            s.joints[0] = v.pos[1] > 0 ? 1 : 0, s.weights[0] = 1;
            vs.push_back(s);
        }
        bar.mesh = camera().video.upload_skinned(vs, box.indices);
        Image checker;
        checker.width = checker.height = 8;
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) {
                const bool red = (x / 2 + y / 2) % 2;
                checker.rgba.insert(checker.rgba.end(), {255, uint8_t(red ? 60 : 255), uint8_t(red ? 40 : 255), 255});
            }
        bar.texture = camera().video.upload_texture(checker);
    }
    SkinnedItem it;
    it.mesh = bar.mesh, it.texture = bar.texture;
    std::array<float, 16> identity{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}, bent = identity;
    const float c = std::cos(bend), s = std::sin(bend);  // rotation about Z around (0, 1, 0)
    bent[0] = c, bent[1] = s, bent[4] = -s, bent[5] = c, bent[12] = s, bent[13] = 1 - c;
    it.bones = {identity, bent};
    const float at[3] = {1.5f, 0, 0}, q[4] = {0, 0, 0, 1};
    it.model = Mat4::object(at, q, 1);
    return it;
}

Image skinned_photo(float bend) {
    View v;
    v.target[0] = 1.5f, v.target[1] = 1, v.distance = 6;
    return camera().video.photo(320, 200, v, {}, Lighting{}, Overlay{}, {skinned_bar(bend)});
}

// cena: 0 = fase de teste (dados/), 1 = noite, 2 = noite com painel, 3 = terreno
Image photo_at_step(long steps, int scene = 0) {
    std::unique_ptr<Game> j;
    if (scene == 4) return skinned_photo(0.6f);
    if (scene == 3) {
        j = std::make_unique<Game>();
        j->scripts.run_text(TERRAIN, "terrain.lua", j->world);
        j->world.loading = false;
        update_terrain(j->world, true);
        static TerrainMeshes terrain;
        terrain.reset(camera().video, TerrainConfig{});  // each photo builds its terrain from scratch
        terrain.sync(camera().video, j->world, true);
        std::vector<DrawItem> scene_items = build_scene(j->world, camera().meshes);
        terrain.add_to_scene(j->world, camera().meshes, scene_items);
        View v;
        v.target[1] = float(terrain_height(j->world.terrain, 0, 0)) + 2, v.distance = 90, v.tilt = 0.35f;
        return camera().video.photo(320, 200, v, scene_items, build_lighting(j->world), build_overlay(j->world, 320, 200));
    }
    if (scene > 0) {
        j = std::make_unique<Game>();
        j->scripts.run_text(NIGHT, "noite.lua", j->world);
        if (scene == 2) j->scripts.run_text(PANEL, "painel.lua", j->world);
        j->world.loading = false;
    } else {
        j = match();
    }
    for (long i = 0; i < steps; i++) step_once(*j);
    return camera().video.photo(320, 200, View{}, build_scene(j->world, camera().meshes), build_lighting(j->world),
                               build_overlay(j->world, 320, 200));
}

const struct {
    const char* name;
    long step;
    int scene;
} PHOTOS[] = {{"level_start", 0, 0}, {"level_step_300", 300, 0}, {"night_0", 0, 1}, {"night_60", 60, 1}, {"panel", 0, 2},
              {"terrain", 0, 3}, {"skinned", 0, 4}};

void check_photo(const std::string& name, long step, int night) {
    Image current = photo_at_step(step, night);
    Image ref = read_png(CLAI_TEST_PHOTOS "/" + name + ".png");
    check(!ref.rgba.empty(), "falta a referencia fotos/" + name + ".png (rode testes --update-photos)");
    ImageDiff d = compare(current, ref, CHANNEL_TOLERANCE);
    if (d.pixels <= int(PIXEL_TOLERANCE * ref.width * ref.height)) return;
    std::filesystem::create_directories(CLAI_FAILED_PHOTOS);
    save_png(CLAI_FAILED_PHOTOS "/" + name + "_atual.png", current);
    if (!d.mask.rgba.empty()) save_png(CLAI_FAILED_PHOTOS "/" + name + "_diferenca.png", d.mask);
    throw std::runtime_error(std::to_string(d.pixels) + " pixels diferentes; veja build/fotos_falhas/" + name + "_*.png");
}

}  // namespace

// The test video card, shared with other test files (only one SDL video per program).
Video& shared_test_video() { return camera().video; }

int reference_photos(const std::string& mode) {
        std::filesystem::create_directories(CLAI_TEST_PHOTOS);
        for (const auto& f : PHOTOS) {
            std::string c = CLAI_TEST_PHOTOS "/" + std::string(f.name) + ".png";
            if (mode == "--update-photos") {
                save_png(c, photo_at_step(f.step, f.scene));
                continue;
            }
            ImageDiff d = compare(photo_at_step(f.step, f.scene), read_png(c), 0);
            std::printf("%s: %d pixels diferentes, maior diferenca %d\n", f.name, d.pixels, d.largest);
        }
        if (mode == "--update-photos") std::printf("%d fotos de referencia regravadas\n", int(std::size(PHOTOS)));
    return 0;
}

void tests_graphics() {
    test("personagem: os ossos dobram a malha na placa", [] {
        ImageDiff d = compare(skinned_photo(0), skinned_photo(0.6f), 2);
        check(d.pixels > 300, "so " + std::to_string(d.pixels) + " pixels mudaram");
    });
    test("noite: farol gira (fotos em passos diferentes mudam)", [] {
        ImageDiff d = compare(photo_at_step(0, 1), photo_at_step(60, 1), 2);
        check(d.pixels > 200, "so " + std::to_string(d.pixels) + " pixels mudaram");
    });
    test("noite: luz e ambiente so na fase", [] {
        Game j;
        j.world.loading = false;
        std::string e;
        try {
            j.scripts.run_text("light { x = 1 }", "t.lua", j.world);
        } catch (const std::exception& x) {
            e = x.what();
        }
        check(e.find("light{} so pode aparecer na fase") != std::string::npos, e);
    });
    test("luz enfraquece e apaga com o combustivel", [] {
        Game j;
        j.scripts.run_text("ground {} sphere { name = 'l', y = 1, fixed = true, values = { oleo = 10 } } "
                              "light { object = 'l', intensity = 2, fuel = 'oleo', low_fuel = 20 } "
                              "beacon { object = 'l', intensity = 4, fuel = 'oleo', low_fuel = 5 }",
                              "f.lua", j.world);
        Lighting l = build_lighting(j.world);
        check(l.points[0].intensity == 1.0f && l.beacon_intensity == 4.0f, "metade da reserva / acima da reserva");
        find_object(j.world, "l")->values["oleo"].number = 0;
        l = build_lighting(j.world);
        check(l.points[0].intensity == 0 && l.beacon_intensity == 0, "sem oleo devia apagar");
    });
    test("fonte: acentos viram letras, o resto vira '?'", [] {
        Font f;
        f.load(CLAI_FONT);
        std::vector<Font::Vertex> v;
        const float white[4] = {1, 1, 1, 1};
        f.write(v, "Óleo", 0, 0, 20, white);
        check(v.size() == 24, "vertices: " + std::to_string(v.size()));
        check(f.width("Ó", 20) != f.width("?", 20) && f.width("€", 20) == f.width("?", 20), "acento errado");
        check(f.width("Óleo", 40) > 1.9f * f.width("Óleo", 20), "tamanho nao muda a largura");
    });
    test("enfeite acompanha o objeto, brilha e some com ele; luz com borda", [] {
        Game j;
        j.scripts.run_text("ground {} sphere { name = 'h', x = 2, y = 1, fixed = true } "
                              "attachment { object = 'h', shape = 'sphere', size = 0.1, x = 0.5, y = 0.2, glow = 1 } "
                              "light { object = 'h', range = 3, edge = 0.2 }", "f.lua", j.world);
        auto scene = build_scene(j.world, {7, 9});
        check(scene.size() == 3 && scene[2].mesh == 9 && scene[2].glow == 1 && scene[0].glow == 0, "enfeite na cena");
        check(std::fabs(scene[2].model.m[12] - 2.5f) < 1e-5f && std::fabs(scene[2].model.m[13] - 1.2f) < 1e-5f, "position");
        check(build_lighting(j.world).points[0].edge == 0.2f, "borda da luz");
        j.world.to_destroy.push_back("h");
        apply_requests(j.world);
        check(build_scene(j.world, {7, 9}).size() == 1, "enfeite ficou sem o objeto");
    });
    test("cena tem um desenho por objeto, com forma e cor", [] {
        auto j = match();
        auto scene = build_scene(j->world, {7, 9});
        check(scene.size() == 60, "desenhos: " + std::to_string(scene.size()));
        check(scene[0].mesh == 7 && scene.back().mesh == 9 && scene.back().color[2] == 1.0f, "chao ou heroi errado");
    });
    test("cor errada na fase explica", [] {
        Game j;
        try {
            j.scripts.run_text("box { name = 'a', color = { 1, 'x', 0 } }", "f.lua", j.world);
            check(false, "nao deu erro");
        } catch (const std::exception& e) {
            check(std::string(e.what()).find("color e uma lista de 3 numeros") != std::string::npos, e.what());
        }
    });
    test("fase com erro mantem explicacao e nao cria partida", [] {
        std::string folder = std::string(CLAI_FAILED_PHOTOS) + "/fase_ruim";
        std::filesystem::create_directories(folder);
        std::ofstream(folder + "/behaviors.lua") << "";
        std::ofstream(folder + "/level.lua") << "box { y = 1 }";
        std::string error;
        check(new_match(folder, error) == nullptr && error.find("objeto sem nome") != std::string::npos, error);
    });
    test("heroi anda na velocidade certa e para", [] {
        auto j = match();
        for (int i = 0; i < 30; i++) j->queue.push_back({0, 1, "move 1 0"}), step_once(*j);
        uint32_t c = find_object(j->world, "heroi")->body;
        check(std::abs(j->world.physics.velocity(c).x - 3) < 0.2, "vx " + std::to_string(j->world.physics.velocity(c).x));
        j->queue.push_back({0, 1, "move 0 0"});
        step_once(*j);
        check(std::abs(j->world.physics.velocity(c).x) < 0.2, "nao parou");
    });
    test("lampada acima do branco brilha em volta; sem brilho, so ela", [] {
        DrawItem bulb;  // a small ball brighter than white in the night
        const float at[3] = {0, 1, 0}, q[4] = {0, 0, 0, 1};
        bulb.mesh = camera().meshes.sphere, bulb.model = Mat4::object(at, q, 0.3f), bulb.glow = 3, bulb.shadow = false;
        View v;
        v.target[1] = 1, v.distance = 6;
        Lighting night;
        night.sky[0] = night.sky[1] = night.sky[2] = night.fog[0] = night.fog[1] = night.fog[2] = 0.03f, night.ambient_light = 0.2f, night.sun = 0;
        Lighting flat = night;
        flat.bloom = 0;
        const Image with = camera().video.photo(160, 100, v, {bulb}, night, Overlay{}, {}), without = camera().video.photo(160, 100, v, {bulb}, flat, Overlay{}, {});
        int ball = 0, halo = 0;
        for (size_t i = 0; i < with.rgba.size(); i += 4) {
            ball += without.rgba[i] > 30;
            halo += without.rgba[i] <= 30 && with.rgba[i] > without.rgba[i] + 3;
        }
        check(ball > 20 && halo > ball, "bola " + std::to_string(ball) + " pixels, brilho em volta " + std::to_string(halo));
    });
    test("cantos escurecidos: chao junto da parede mais escuro; longe dela, igual", [] {
        const float q[4] = {0, 0, 0, 1}, wall_at[3] = {0, 1.5f, -1}, floor_at[3] = {0, -0.05f, 0};
        DrawItem wall, ground;
        Mat4 thin, flat;
        thin.m[0] = 8, thin.m[5] = 3, thin.m[10] = 0.2f;
        flat.m[0] = 8, flat.m[5] = 0.1f, flat.m[10] = 8;
        wall.mesh = ground.mesh = camera().meshes.cube;
        wall.model = Mat4::object(wall_at, q, 1) * thin, ground.model = Mat4::object(floor_at, q, 1) * flat;
        View v;
        v.target[1] = 0.5f, v.distance = 5, v.tilt = 0.5f;
        Lighting on;
        on.bloom = 0, on.sun = 0;
        Lighting off = on;
        off.ao = 0;
        const Image a = camera().video.photo(160, 100, v, {wall, ground}, on, Overlay{}, {}), b = camera().video.photo(160, 100, v, {wall, ground}, off, Overlay{}, {});
        int darker = 0, lighter = 0;
        for (size_t i = 0; i < a.rgba.size(); i += 4) darker += a.rgba[i + 1] + 4 < b.rgba[i + 1], lighter += a.rgba[i + 1] > b.rgba[i + 1] + 1;
        check(darker > 200 && lighter == 0, std::to_string(darker) + " pixels mais escuros, " + std::to_string(lighter) + " mais claros");
    });
    test("chao molhado: sob o telhado seco, ao ar livre molhado", [] {
        const float q[4] = {0, 0, 0, 1}, roof_at[3] = {-4, 3, 0}, floor_at[3] = {0, -0.05f, 0};
        DrawItem roof, ground;
        Mat4 slab, flat;
        slab.m[0] = 8, slab.m[5] = 0.1f, slab.m[10] = 16;
        flat.m[0] = 16, flat.m[5] = 0.1f, flat.m[10] = 16;
        roof.mesh = ground.mesh = camera().meshes.cube, ground.ground = true;
        roof.model = Mat4::object(roof_at, q, 1) * slab, ground.model = Mat4::object(floor_at, q, 1) * flat;
        View v;
        v.target[1] = 0.5f, v.distance = 8, v.tilt = 0.2f;  // the eye under the roof's height: the floor under it shows
        Lighting dry;
        dry.bloom = 0, dry.sun = 0, dry.ao = 0;
        Lighting wet = dry;
        wet.wet = 1;
        const Image a = camera().video.photo(160, 100, v, {roof, ground}, wet, Overlay{}, {}), b = camera().video.photo(160, 100, v, {roof, ground}, dry, Overlay{}, {});
        int covered = 0, open = 0;
        for (int y = 70; y < 100; y++)
            for (int x = 0; x < 160; x++) {
                const size_t i = (size_t(y) * 160 + size_t(x)) * 4;
                const bool changed = std::abs(int(a.rgba[i + 1]) - int(b.rgba[i + 1])) > 2;
                if (x < 60) covered += changed;
                else if (x >= 100) open += changed;
            }
        check(covered < 30 && open > 600, std::to_string(covered) + " mudados sob o telhado, " + std::to_string(open) + " ao ar livre");
    });
    test("parede comprida e fina com o meio fora da tela continua desenhada", [] {
        const float at[3] = {0, 1, 14}, q[4] = {0, 0, 0, 1};  // thin across, 40 m along the view; its middle behind the eye
        DrawItem wall;
        Mat4 sides;
        sides.m[0] = 0.1f, sides.m[5] = 3, sides.m[10] = 20;
        wall.mesh = camera().meshes.cube, wall.model = Mat4::object(at, q, 1) * sides;
        View v;
        v.target[0] = 1.5f, v.target[1] = 1, v.yaw = 0, v.tilt = 0, v.distance = 6;
        const Image with = camera().video.photo(64, 64, v, {wall}, Lighting{}, Overlay{}, {}), without = camera().video.photo(64, 64, v, {}, Lighting{}, Overlay{}, {});
        check(with.rgba != without.rgba, "a parede sumiu");
    });
    test("personagem transparente: mistura com o fundo, sem ele por dentro; solid 0 nao desenha", [] {
        View v;
        v.target[0] = 1.5f, v.target[1] = 1, v.distance = 6;
        DrawItem held;  // and a thing it holds, beside it
        const float at[3] = {2.6f, 1, 0}, q[4] = {0, 0, 0, 1};
        SkinnedItem bar = skinned_bar(0);
        held.mesh = camera().meshes.cube, held.model = Mat4::object(at, q, 0.3f), held.ghost = bar.ghost = true;
        auto shot = [&](float solid) {
            v.solid = solid;
            return camera().video.photo(160, 100, v, {held}, raw_light(), Overlay{}, {bar});
        };
        const Image full = shot(1), half = shot(0.5f), none = shot(0);
        int mixed = 0, wrong = 0, changed = 0;
        for (size_t i = 0; i < full.rgba.size(); i++) {
            const int a = full.rgba[i], b = none.rgba[i], m = half.rgba[i];
            changed += a != b, mixed += a != b && std::abs(m - (a + b) / 2) <= 3, wrong += std::abs(m - (a + b) / 2) > 3;
        }
        check(changed > 1000 && wrong < changed / 50, "mudaram " + std::to_string(changed) + ", na mistura certa " + std::to_string(mixed) + ", fora " + std::to_string(wrong));
    });
    test("relevo e brilho no personagem: mapa liso nao muda nada, inclinado muda a luz, liso brilha", [] {
        auto one_color = [](int r, int g, int b) {
            Image map;
            map.width = map.height = 2;
            for (int k = 0; k < 4; k++) map.rgba.insert(map.rgba.end(), {uint8_t(r), uint8_t(g), uint8_t(b), 255});
            return camera().video.upload_texture(map);
        };
        auto light = [](int normal_map, int rough_map) {
            SkinnedItem bar = skinned_bar(0);
            bar.normal_map = normal_map, bar.rough_map = rough_map;
            View v;
            v.target[0] = 1.5f, v.target[1] = 1, v.distance = 6;
            const Image img = camera().video.photo(160, 100, v, {}, raw_light(), Overlay{}, {bar});
            long sum = 0;
            for (uint8_t c : img.rgba) sum += c;
            return sum;
        };
        const long plain = light(-1, -1), flat = light(one_color(128, 128, 255), -1), tilted = light(one_color(230, 128, 200), -1), smooth = light(-1, one_color(60, 60, 60));
        check(std::labs(flat - plain) < plain / 500, "liso mudou: " + std::to_string(flat - plain));
        check(std::labs(tilted - plain) > 1000, "inclinado igual: " + std::to_string(tilted - plain));
        check(smooth != plain, "brilho sem efeito");
    });
    for (const auto& f : PHOTOS)
        test((std::string("foto confere: ") + f.name).c_str(), [&] { check_photo(f.name, f.step, f.scene); });

}
