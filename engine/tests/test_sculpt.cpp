// Terrain sculpting (the editor's brush): the layer over the rules, its files per tile, undo, the calm city.
#include "terrain_draw.h"
#include "editor.h"
#include "scene.h"
#include "support.h"
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>

namespace {

const char* LAND = R"(
terrain { seed = 3, size = 512, chunk = 64, height = 20, load_radius = 100 }
)";

void prepare(Game& j, const std::string& folder = "") {
    j.world.folder = folder;
    j.scripts.run_text(LAND, "level.lua", j.world);
    j.world.loading = false;
    update_terrain(j.world, true);
}

}  // namespace

void tests_sculpt() {
    test("pincel: levantar sobe no meio, nada fora do raio; o chao da fisica sobe junto", [] {
        Game j;
        prepare(j);
        Editor e;
        e.toggle(j.world);
        const double before = terrain_height(j.world.terrain, 10, 10), far = terrain_height(j.world.terrain, 30, 10);
        for (int i = 0; i < 5; i++) check(e.run(std::string(i ? "sculpt+" : "sculpt") + " raise 10 10 6 0.4", j.world).ok, "comando");
        check(std::fabs(terrain_height(j.world.terrain, 10, 10) - before - 2) < 0.05, "subiu " + num(terrain_height(j.world.terrain, 10, 10) - before));
        check(terrain_height(j.world.terrain, 30, 10) == far, "fora do raio mudou");
        const double hit = j.world.physics.raycast({10, 100, 10}, {10, -100, 10});
        check(std::fabs((100 - hit * 200) - terrain_height(j.world.terrain, 10, 10)) < 0.1, "fisica em " + num(100 - hit * 200));
        check(e.run("undo", j.world).ok && std::fabs(terrain_height(j.world.terrain, 10, 10) - before) < 1e-9, "desfazer volta a pincelada toda");
        check(e.run("redo", j.world).ok && terrain_height(j.world.terrain, 10, 10) > before + 1.9, "refazer");
    });
    test("pincel: aplainar chega na altura; borda entre pedacos fica igual dos dois lados", [] {
        Game j;
        prepare(j);
        Editor e;
        e.toggle(j.world);
        for (int i = 0; i < 30; i++) e.run(std::string(i ? "sculpt+" : "sculpt") + " flatten 64 0 8 1 5", j.world);
        check(std::fabs(terrain_height(j.world.terrain, 64, 0) - 5) < 0.02, "altura " + num(terrain_height(j.world.terrain, 64, 0)));
        check(std::fabs(terrain_height(j.world.terrain, 63, 1) - 5) < 0.3, "perto " + num(terrain_height(j.world.terrain, 63, 1)));
        const std::vector<float> a = chunk_heights(j.world.terrain, 0, 0), b = chunk_heights(j.world.terrain, 1, 0);
        for (int r = 0; r < 64; r++) check(a[size_t(r * 64 + 63)] == b[size_t(r * 64)], "borda diferente na linha " + std::to_string(r));
        check(!e.run("sculpt dig 0 0 4 1", j.world).ok && !e.run("sculpt raise 0 0", j.world).ok, "erros explicam");
    });
    test("pincel: arquivos por pedaco, lidos de volta pela fase; vazio apaga o arquivo", [] {
        const std::string folder = (std::filesystem::temp_directory_path() / "claie_sculpt_test").string();
        std::filesystem::remove_all(folder);
        std::filesystem::create_directories(folder);
        std::ofstream(folder + "/behaviors.lua") << "";
        std::ofstream(folder + "/level.lua") << LAND;
        Game j;
        prepare(j, folder);
        Editor e;
        e.toggle(j.world);
        e.run("sculpt raise 70 -2 5 1.5", j.world);  // across the line z = 0: two tiles
        e.edits.save_terrain(folder);
        check(std::filesystem::exists(folder + "/terrain/1_-1.ter") && std::filesystem::exists(folder + "/terrain/1_0.ter"), "arquivos dos pedacos tocados");
        check(!std::filesystem::exists(folder + "/terrain/0_0.ter"), "pedaco nao tocado sem arquivo");
        const double h = terrain_height(j.world.terrain, 70, -2);
        std::string error;
        auto k = new_match(folder, error);
        check(k != nullptr, error);
        check(terrain_height(k->world.terrain, 70, -2) == h, "lido de volta: " + num(terrain_height(k->world.terrain, 70, -2)) + " x " + num(h));
        e.run("undo", j.world);
        e.edits.save_terrain(folder);
        check(!std::filesystem::exists(folder + "/terrain/1_-1.ter"), "desfeito: arquivo apagado");
        std::filesystem::remove_all(folder);
    });
    test("terreno calmo: plano no meio, sem arvores; morros voltam depois da borda", [] {
        Game j;
        j.scripts.run_text("terrain { seed = 3, size = 1024, chunk = 64, height = 40, flat_radius = 100, flat_blend = 50, trees = 20 }", "l.lua", j.world);
        const TerrainConfig& t = j.world.terrain;
        const double mid = terrain_height(t, 0, 0);
        check(terrain_height(t, 60, -70) == mid && terrain_height(t, -99, 0) == mid, "plano no meio");
        double spread = 0;
        for (int i = 0; i < 20; i++) spread = std::fmax(spread, std::fabs(terrain_height(t, 200 + i * 7, 0) - mid));
        check(spread > 1, "morros fora: " + num(spread));
        for (const PropPlan& p : chunk_props(t, 0, 0)) check(p.x * p.x + p.z * p.z >= 100 * 100, "arvore na cidade");
    });
    test("chao sem emenda: dois pedacos vizinhos tem a mesma luz e a mesma cor na borda (foto do dono, 16/12/2026)", [] {
        TerrainConfig c;
        c.enabled = true, c.seed = 33, c.height = 150;
        const int n = c.samples;
        const auto began = std::chrono::steady_clock::now();
        const Mesh west = chunk_mesh_from(c, 2, 2), east = chunk_mesh_from(c, 3, 2), north = chunk_mesh_from(c, 2, 3);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count() / 3;
        double worst = 0;
        auto same = [&](const Vertex& a, const Vertex& b) {
            for (int k = 0; k < 3; k++) worst = std::max({worst, double(std::fabs(a.normal[k] - b.normal[k])), double(std::fabs(a.color[k] - b.color[k]))});
        };
        for (int k = 0; k < n; k++) {
            same(west.vertices[size_t(k * n + n - 1)], east.vertices[size_t(k * n)]);
            same(west.vertices[size_t((n - 1) * n + k)], north.vertices[size_t(k)]);
            const Vertex &edge = west.vertices[size_t(k * n + n - 1)], &beside = west.vertices[size_t(k * n + n - 2)];
            worst = std::max(worst, double(std::fabs(edge.normal[0] - beside.normal[0])) - 0.1);  // nor a line along it
        }
        check(worst < 1e-3, "diferenca de " + num(worst));
        check(ms < 50, "pedaco em " + num(ms) + " ms");
    });
    test("arvores e pedras: o pincel tira, traz de volta, desfaz; o arquivo guarda; o chao nao muda", [] {
        Game j;
        j.scripts.run_text("terrain { seed = 3, size = 512, chunk = 64, height = 20, load_radius = 100, trees = 40, rocks = 20 }", "l.lua", j.world);
        Editor e;
        e.toggle(j.world);
        const double x = 32, z = 32, h = terrain_height(j.world.terrain, x, z);
        auto near = [&] {
            int n = 0;
            for (const PropPlan& p : chunk_props(j.world.terrain, 0, 0)) n += std::hypot(p.x - x, p.z - z) < 18;
            return n;
        };
        const int before = near();
        check(before > 3, "arvores no lugar: " + std::to_string(before));
        check(e.run("sculpt clear 32 32 20 1", j.world).ok && near() == 0, "tirar: ficaram " + std::to_string(near()));
        check(terrain_height(j.world.terrain, x, z) == h, "o chao mudou");
        const TerrainTile& t = *j.world.terrain.layer->tiles.at({0, 0});
        TerrainTile back;
        check(read_tile(write_tile(t, 63), 63, back).empty() && back.bare == t.bare && back.firm.empty() && back.cm == t.cm, "arquivo");
        check(e.run("sculpt raise 32 32 10 1", j.world).ok && near() == 0, "esculpir depois nao traz de volta");
        check(e.run("sculpt grow 32 32 20 1", j.world).ok && near() == before, "trazer de volta: " + std::to_string(near()));
        e.run("undo", j.world);
        check(near() == 0, "desfazer");
    });
    test("voltar a uma versao do mapa traz tambem as arvores tiradas (mesma altura, outro chao limpo)", [] {
        Game j;
        j.scripts.run_text("terrain { seed = 3, size = 512, chunk = 64, height = 20, load_radius = 100, trees = 40 }", "l.lua", j.world);
        Editor e;
        e.toggle(j.world);
        e.run("sculpt raise 32 32 10 1", j.world), e.run("sculpt clear 32 32 10 1", j.world);
        World saved_version;
        saved_version.terrain = j.world.terrain;  // raised and cleared
        e.run("undo", j.world);
        e.edits.replace(saved_version);
        check(!e.edits.layer()->tiles.at({0, 0})->bare.empty(), "as arvores voltaram");
    });
}
