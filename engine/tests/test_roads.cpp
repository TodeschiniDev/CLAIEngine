// Roads drawn in the editor: the curve through the points, the ground under them, files, undo.
#include "editor.h"
#include "scene.h"
#include "support.h"
#include <cmath>
#include <filesystem>
#include <fstream>

namespace {

const char* HILLS = R"(
terrain { seed = 5, size = 1024, chunk = 64, height = 40, load_radius = 120, trees = 30 }
)";

void prepare(Game& j, const std::string& folder = "") {
    j.world.folder = folder;
    j.scripts.run_text(HILLS, "level.lua", j.world);
    j.world.loading = false;
    update_terrain(j.world, true);
}

// Mouse at the screen point of ground (x, z); button 0 up, 1 pressed now, 2 held, 3 let go; the commands.
std::vector<std::string> mouse(Editor& e, Game& j, View& v, double x, double z, int press, float shift = 0, bool alt = false) {
    const float p[3] = {float(x), float(terrain_height(j.world.terrain, x, z)) + 0.3f, float(z)};
    Controls c;
    v.to_screen(p, 640, 400, c.mouse_x, c.mouse_y);
    c.mouse_x += shift, c.free = alt;
    c.mouse_left = press == 1 || press == 2, c.mouse_left_down = press == 1, c.mouse_left_up = press == 3;
    return e.input(j.world, v, c, 0.01f, 640, 400);
}

}  // namespace

void tests_roads() {
    test("estrada: encaixe em angulo redondo (com guia e numeros), no meio de outra estrada; Alt solta", [] {
        Game j;
        prepare(j);
        Editor e;
        e.toggle(j.world);
        e.run("road_new street 8 60 -20", j.world), e.run("road_add road_001 60 20", j.world);
        e.run("road_new street 8 0 0", j.world), e.run("road_add road_002 30 0", j.world);
        e.road_tool = true;
        View v;
        v.target[0] = 35, v.target[1] = float(terrain_height(j.world.terrain, 35, 0)), v.target[2] = 5, v.distance = 60;
        const double ax = 30 + 20 * std::cos(1.536), az = 20 * std::sin(1.536);  // 88 degrees from the road
        mouse(e, j, v, ax, az, 0);
        bool numbers = false;
        for (const Editor::Label& t : e.gizmo_labels) numbers = numbers || t.text.find("20 m   curva 90") == 0;
        check(numbers, e.gizmo_labels.empty() ? "sem numeros" : e.gizmo_labels[0].text);
        std::vector<std::string> out = mouse(e, j, v, ax, az, 1);
        check(out.size() == 1 && out[0] == "road_add road_002 30.00 20.00", out.empty() ? "nada" : out[0]);
        mouse(e, j, v, ax, az, 3), e.run("road_erase road_002 2", j.world);
        out = mouse(e, j, v, ax, az, 1, 0, true);
        check(out.size() == 1 && out[0] != "road_add road_002 30.00 20.00", "Alt: sem encaixe");
        mouse(e, j, v, ax, az, 3), e.run("road_erase road_002 2", j.world);
        out = mouse(e, j, v, 62, 5, 1);
        check(out.size() == 1 && out[0].rfind("road_add road_002 60.00 ", 0) == 0, out.empty() ? "nada" : out[0]);  // on the middle line
    });
    test("estrada: alca pega pelos pixels, quase na alca nao cria ponto, previa azul ao arrastar", [] {
        Game j;
        prepare(j);
        Editor e;
        e.toggle(j.world);
        e.run("road_new street 8 0 0", j.world), e.run("road_add road_001 30 0", j.world);
        e.road_tool = true;  // chosen: point 1 at (30, 0); its automatic handle reaches (40, 0)
        View v;
        v.target[0] = 30, v.target[1] = float(terrain_height(j.world.terrain, 30, 0)), v.target[2] = 0, v.distance = 40;
        mouse(e, j, v, 40, 0, 0, 18);
        check(mouse(e, j, v, 40, 0, 1, 18).empty() && !e.message.empty(), "clique ao lado: nada");
        mouse(e, j, v, 40, 0, 3, 18);
        mouse(e, j, v, 40, 0, 0);
        mouse(e, j, v, 40, 0, 1);
        mouse(e, j, v, 40, 8, 2);
        size_t blue = 0;
        for (const Editor::Line& l : e.gizmo_lines) blue += (l.color & 0xffffff) == 0xffdc3c;
        check(blue > 10, "previa: " + std::to_string(blue) + " linhas");
        const std::vector<std::string> out = mouse(e, j, v, 40, 8, 3);
        check(out.size() == 1 && out[0].rfind("road_handle road_001 1 ", 0) == 0, out.empty() ? "nada" : out[0]);
        mouse(e, j, v, 10, 15, 0);
        check(mouse(e, j, v, 10, 15, 1).at(0).rfind("road_add road_001 ", 0) == 0, "longe: ponto novo");
        mouse(e, j, v, 10, 15, 3);
        mouse(e, j, v, 15, 1, 0);
        check(mouse(e, j, v, 15, 1, 1).at(0).rfind("road_insert road_001 1 ", 0) == 0, "sobre a estrada: ponto no meio");
        mouse(e, j, v, 15, 1, 3);
        Controls esc;
        esc.toggle_pause = true;
        e.input(j.world, v, esc, 0.01f, 640, 400);
        check(e.road.empty(), "Esc: nenhuma escolhida");
    });
    test("estrada: passa pelos pontos, plana de lado, sobe no maximo 8%, chao segue a pista", [] {
        Game j;
        prepare(j);
        Editor e;
        e.toggle(j.world);
        check(e.run("road_new highway 10 -60 -20", j.world).ok, "nova");
        e.run("road_add road_001 0 30", j.world);
        e.run("road_add road_001 70 10", j.world);
        const RoadShape& s = j.world.terrain.roads->roads.at(0);
        auto passes = [&](double x, double z) {
            double best = 1e9;
            for (size_t k = 0; k < s.x.size(); k++) best = std::fmin(best, std::hypot(s.x[k] - x, s.z[k] - z));
            return best < 0.6;
        };
        check(passes(-60, -20) && passes(0, 30) && passes(70, 10), "nao passa pelos pontos");
        for (size_t k = 1; k < s.y.size(); k++) {
            const double ds = std::hypot(s.x[k] - s.x[k - 1], s.z[k] - s.z[k - 1]);
            check(std::fabs(s.y[k] - s.y[k - 1]) <= 0.08 * ds + 1e-6 + 0.08 * std::fabs(ds - 1), "sobe demais no metro " + std::to_string(k));
        }
        const size_t mid = s.x.size() / 2;
        const double fx = s.x[mid + 1] - s.x[mid - 1], fz = s.z[mid + 1] - s.z[mid - 1], len = std::hypot(fx, fz);
        const double lx = s.x[mid] - fz / len * 4, lz = s.z[mid] + fx / len * 4, rx = s.x[mid] + fz / len * 4, rz = s.z[mid] - fx / len * 4;
        check(std::fabs(terrain_height(j.world.terrain, lx, lz) - s.y[mid]) < 0.05 && std::fabs(terrain_height(j.world.terrain, rx, rz) - s.y[mid]) < 0.05,
              "nao plana de lado");
        const double hit = j.world.physics.raycast({s.x[mid], 200, s.z[mid]}, {s.x[mid], -200, s.z[mid]});
        check(std::fabs((200 - hit * 400) - s.y[mid]) < 0.15, "fisica fora da pista: " + num(200 - hit * 400) + " x " + num(s.y[mid]));
        for (const LoadedChunk& c : j.world.state.chunks)
            for (const PropPlan& p : chunk_props(j.world.terrain, c.cx, c.cz)) check(!on_road(*j.world.terrain.roads, p.x, p.z), "arvore na pista");
    });
    test("estrada: subida maxima e barranco de cada uma: mexem menos no morro; sem eles, como antes", [] {
        Game j;
        prepare(j);
        const TerrainConfig wild = j.world.terrain;
        Editor e;
        e.toggle(j.world);
        e.run("road_new dirt 5 -60 -20", j.world), e.run("road_add road_001 70 60", j.world);
        check(e.edits.road("road_001")->climb == 18, "terra nasce com 18%");
        auto moved = [&] {  // how much the ground changed, all around the road
            double sum = 0;
            for (double x = -80; x <= 90; x += 2)
                for (double z = -50; z <= 90; z += 2) sum += std::fabs(terrain_height(j.world.terrain, x, z) - terrain_height(wild, x, z));
            return sum;
        };
        auto steepest = [&] {
            const RoadShape& s = j.world.terrain.roads->roads.at(0);
            double most = 0;
            for (size_t k = 1; k + 1 < s.y.size(); k++) most = std::fmax(most, std::fabs(s.y[k] - s.y[k - 1]));
            return most;
        };
        check(e.run("road_climb road_001 2", j.world).ok && steepest() <= 0.02 + 1e-9, num(steepest()));
        const double flat = moved();
        e.run("road_climb road_001 25", j.world);
        const double steep = moved();
        check(steepest() <= 0.25 + 1e-9 && steep < flat * 0.7, "2%: " + num(flat) + ", 25%: " + num(steep));
        e.run("road_climb road_001 2", j.world), e.run("road_bank road_001 0.5", j.world);
        check(moved() < flat * 0.85, "barranco estreito: " + num(moved()) + " de " + num(flat));
        Road r = *e.edits.road("road_001"), back;
        back.name = r.name;
        check(read_road(write_road(r), back).empty() && back == r, write_road(r));
        check(!e.run("road_climb road_001 40", j.world).ok && !e.run("road_bank road_001 9", j.world).ok && !read_road("climb 90\n", back).empty(), "fora do limite");
        e.run("road_new street 8 200 200", j.world), e.run("road_set road_002 highway 10", j.world);
        check(e.edits.road("road_002")->climb == 8, "trocar o tipo troca o padrao");
        Road old = r;
        old.climb = old.bank = -1;  // a file from before: 8% and 1.5
        set_roads(j.world, {old});
        const double before = moved();
        old.climb = 8, old.bank = 1.5;
        set_roads(j.world, {old});
        check(moved() == before && road_climb(Road{}) == 8, "arquivo antigo");
    });
    test("estrada: alca arrastada, desfazer, arquivo por estrada lido de volta pela fase", [] {
        const std::string folder = (std::filesystem::temp_directory_path() / "claie_road_test").string();
        std::filesystem::remove_all(folder);
        std::filesystem::create_directories(folder);
        std::ofstream(folder + "/behaviors.lua") << "";
        std::ofstream(folder + "/level.lua") << HILLS;
        Game j;
        prepare(j, folder);
        Editor e;
        e.toggle(j.world);
        e.run("road_new street 8 0 0", j.world);
        e.run("road_add road_001 40 0", j.world);
        const double straight = terrain_height(j.world.terrain, 20, 10);
        check(e.run("road_handle road_001 0 15 25", j.world).ok, "alca");
        check(j.world.terrain.roads->roads[0].z[20] > 5, "a curva nao seguiu a alca");
        e.edits.save_roads(folder);
        check(std::filesystem::exists(folder + "/roads/road_001.road"), "arquivo");
        std::string error;
        auto k = new_match(folder, error);
        check(k != nullptr, error);
        check(k->world.roads == j.world.roads && terrain_height(k->world.terrain, 20, 10) == terrain_height(j.world.terrain, 20, 10), "lida de volta");
        e.run("undo", j.world);
        check(!j.world.roads[0].points[0].manual && terrain_height(j.world.terrain, 20, 10) == straight, "desfazer a alca");
        e.run("road_delete road_001", j.world);
        e.edits.save_roads(folder);
        check(!std::filesystem::exists(folder + "/roads/road_001.road") && !j.world.terrain.roads, "apagada");
        check(!e.run("road_add road_009 1 1", j.world).ok && !e.run("road_new tunnel 8 0 0", j.world).ok, "erros explicam");
        std::filesystem::remove_all(folder);
    });
}
