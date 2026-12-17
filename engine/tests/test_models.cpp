// Archetypes: the blockout is swapped for the final model when the .glb is in the assets folder.
#include "static_model.h"
#include "drawer.h"
#include "support.h"
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>

Video& shared_test_video();  // test_graphics.cpp

namespace {

// Smallest .glb: one red triangle (POSITION and NORMAL), written by hand (GLB = header + JSON + binary).
void write_triangle_glb(const std::string& path) {
    const float data[18] = {0, 0, 0, 1, 0, 0, 0, 1, 0,   // positions
                            0, 0, 1, 0, 0, 1, 0, 0, 1};  // normals
    std::string json =
        R"({"asset":{"version":"2.0"},"buffers":[{"byteLength":72}],)"
        R"("bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":36},{"buffer":0,"byteOffset":36,"byteLength":36}],)"
        R"("accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3","min":[0,0,0],"max":[1,1,0]},)"
        R"({"bufferView":1,"componentType":5126,"count":3,"type":"VEC3"}],)"
        R"("materials":[{"pbrMetallicRoughness":{"baseColorFactor":[1,0,0,1]}}],)"
        R"("meshes":[{"primitives":[{"attributes":{"POSITION":0,"NORMAL":1},"material":0}]}],)"
        R"("nodes":[{"mesh":0}],"scenes":[{"nodes":[0]}],"scene":0})";
    while (json.size() % 4) json += ' ';
    const uint32_t total = 12 + 8 + uint32_t(json.size()) + 8 + 72;
    std::ofstream f(path, std::ios::binary);
    auto u32 = [&](uint32_t v) { f.write(reinterpret_cast<const char*>(&v), 4); };
    u32(0x46546C67), u32(2), u32(total);                    // "glTF", version 2
    u32(uint32_t(json.size())), u32(0x4E4F534A), f << json;  // "JSON"
    u32(72), u32(0x004E4942);                               // "BIN"
    f.write(reinterpret_cast<const char*>(data), 72);
}

const char* LEVEL = R"(
archetype { name = "crate", visual = "crate.glb", scale = 2 }
ground {}
box { name = "c", y = 0.5, size = 0.5, archetype = "crate" }
box { name = "plain", x = 3, y = 0.5 }
)";

}  // namespace

void tests_models() {
    test("desenho suave: entre a posicao de antes do passo e a de agora", [] {
        Game j;
        j.scripts.run_text("sphere { name = 'b', y = 10, radius = 0.5 }", "f.lua", j.world);
        j.world.loading = false;
        Smoothing s;
        s.remember(j.world);
        const double before = j.world.physics.position(find_object(j.world, "b")->body).y;
        step_once(j);
        const double now = j.world.physics.position(find_object(j.world, "b")->body).y;
        const Object& o = *find_object(j.world, "b");
        s.alpha = 0;
        check(s.position(j.world, o).y == before, "alpha 0 devia ser a posicao de antes");
        s.alpha = 0.5;
        check(std::fabs(s.position(j.world, o).y - (before + now) / 2) < 1e-9, "alpha 0,5 devia ser o meio");
        s.before.clear();
        check(s.position(j.world, o).y == now, "sem lembranca, a posicao de agora");
    });
    test("modelo .glb: le triangulos, normais e a cor do material", [] {
        const std::string dir = std::string(CLAI_FAILED_PHOTOS) + "/assets";
        std::filesystem::create_directories(dir);
        write_triangle_glb(dir + "/crate.glb");
        Mesh m = load_glb(dir + "/crate.glb");
        check(m.vertices.size() == 3 && m.indices.size() == 3, "malha: " + std::to_string(m.vertices.size()));
        check(m.vertices[0].color[0] == 1 && m.vertices[0].color[1] == 0 && m.vertices[1].normal[2] == 1, "cor ou normal");
        check(contains(error_of([&] { load_glb(dir + "/nao_existe.glb"); }), "nao encontrado"), "erro de arquivo faltando");
    });
    test("arquetipo: com o .glb usa o modelo; sem ele, a blocagem; a simulacao nao muda", [] {
        const std::string with = std::string(CLAI_FAILED_PHOTOS) + "/assets", without = std::string(CLAI_FAILED_PHOTOS) + "/sem_assets";
        std::filesystem::create_directories(with), std::filesystem::create_directories(without);
        write_triangle_glb(with + "/crate.glb");
        Game a, b;
        a.scripts.run_text(LEVEL, "f.lua", a.world), b.scripts.run_text(LEVEL, "f.lua", b.world);
        a.world.loading = b.world.loading = false;
        Video& v = shared_test_video();
        Drawer final_art(v, with), blockout(v, without);
        final_art.wait_for_terrain = blockout.wait_for_terrain = true;
        auto sa = final_art.scene(v, a.world), sb = blockout.scene(v, b.world);
        check(sa[1].mesh != final_art.meshes.cube && sa[1].model.m[0] == 2, "modelo nao entrou (ou escala errada)");
        check(sb[1].mesh == blockout.meshes.cube, "sem o arquivo devia ficar a blocagem");
        check(sa[2].mesh == final_art.meshes.cube, "objeto sem arquetipo mudou");
        for (int i = 0; i < 120; i++) step_once(a), step_once(b);
        check(fingerprint(a.world) == fingerprint(b.world), "o modelo mudou a simulacao");
    });
    test("desenho: peca de tipo nao registrado nao derruba o jogo; escada vira degraus", [] {
        Game j;
        j.scripts.run_text("archetype { name = 'flight', stairs = true }", "f.lua", j.world);
        for (const char* kind : {"fence_unknown", "flight"}) {  // the valley closed on opening, 17/12/2026
            Object o;
            o.name = o.archetype = kind, o.movable = false;
            o.half_x = 1, o.half_height = 1.9, o.half_z = 2.7, o.origin = {0, 1.9, 0};
            add_object(j.world, o);
        }
        j.world.loading = false;
        Video& v = shared_test_video();
        Drawer d(v, CLAI_FAILED_PHOTOS);
        d.wait_for_terrain = true;
        check(d.scene(v, j.world).size() == 21, "desenhos: " + std::to_string(d.scene(v, j.world).size()));
    });
    test("kit urbano (so na maquina do dono): parede com porta em 5 partes, cada uma com a sua textura", [] {
        const std::string wall = std::string(CLAI_TEST_DATA) + "/../../../prototipos/p5-world/assets/city/SM_Wall_Ext_Door.fbx";
        if (!std::filesystem::exists(wall)) return;
        const std::vector<ModelPart> parts = load_fbx_parts(wall);
        check(parts.size() == 5, std::to_string(parts.size()) + " partes");
        for (const ModelPart& p : parts) check(contains(p.texture, "_Albedo.jpg") && std::filesystem::exists(p.texture), "textura: " + p.texture);
        float top = 0;
        for (const ModelPart& p : parts)
            for (const Vertex& v : p.mesh.vertices) top = std::max(top, v.pos[1]);
        check(std::fabs(top - 3) < 0.01f, "altura " + std::to_string(top));
    });
    test("editor: caixa do tamanho do modelo (metades com a escala do arquetipo); sem modelo, nao sabe", [] {
        const std::string with = std::string(CLAI_FAILED_PHOTOS) + "/assets", without = std::string(CLAI_FAILED_PHOTOS) + "/sem_assets";
        write_triangle_glb(with + "/crate.glb");  // triangle from (0,0,0) to (1,1,0); scale 2
        Game a;
        a.scripts.run_text(LEVEL, "f.lua", a.world);
        ModelCache models(with), none(without);
        float half[3];
        check(models.half_size(shared_test_video(), a.world, "crate", half), "mediu");
        check(half[0] == 1 && half[1] == 1 && half[2] == 0, "metades " + std::to_string(half[0]) + " " + std::to_string(half[2]));
        check(!none.half_size(shared_test_video(), a.world, "crate", half), "sem o arquivo");
    });
}
