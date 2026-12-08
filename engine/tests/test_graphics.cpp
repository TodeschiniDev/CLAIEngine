// Testes de imagem: cena, fotos de teste (placa simulada), controles.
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
    }
};
Camera& camera() {
    static Camera c;
    return c;
}

// Noite de teste: escuro, nevoa, luz presa a uma esfera e um farol girando.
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

// Painel com acento, sobre a noite: o tanque fica escondido debaixo do chao.
const char* PANEL = R"(
box { name = "tanque", y = -5, fixed = true, values = { oleo = 60 } }
panel { object = "tanque", value = "oleo", label = "Óleo do farol", max = 100 }
)";

// Terrain seen from above a hill: ground chunks, sea, trees and rocks (scene 3).
const char* TERRAIN = R"(
environment { fog_start = 60, fog_end = 260 }
terrain { seed = 11, size = 1024, chunk = 64, height = 40, load_radius = 200, trees = 10, rocks = 5 }
)";

// cena: 0 = fase de teste (dados/), 1 = noite, 2 = noite com painel, 3 = terreno
Image photo_at_step(long steps, int scene = 0) {
    std::unique_ptr<Game> j;
    if (scene == 3) {
        j = std::make_unique<Game>();
        j->scripts.run_text(TERRAIN, "terrain.lua", j->world);
        j->world.loading = false;
        update_terrain(j->world, true);
        static TerrainMeshes terrain;
        terrain.reset(camera().video);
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
              {"terrain", 0, 3}};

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
    test("botao de acao vira comando", [] {
        View v;
        bool walking = false;
        PlayerInput c;
        c.action = c.forward = true;
        check(player_command(c, v, walking) == "action", player_command(c, v, walking));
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
    test("teclas viram comando relativo a camera", [] {
        View v;
        v.yaw = 0;
        bool walking = false;
        PlayerInput c;
        c.forward = true;
        check(player_command(c, v, walking) == "move 0.000 -1.000", player_command(c, v, walking));
        c.forward = false;
        check(player_command(c, v, walking) == "move 0 0", "soltar a tecla para o heroi");
        check(player_command(c, v, walking).empty(), "parado nao manda nada");
        c.jump = c.right = true;
        check(player_command(c, v, walking) == "jump", "pular tem prioridade");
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
    for (const auto& f : PHOTOS)
        test((std::string("foto confere: ") + f.name).c_str(), [&] { check_photo(f.name, f.step, f.scene); });

}
