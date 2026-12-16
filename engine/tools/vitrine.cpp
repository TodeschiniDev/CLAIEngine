// vitrine (pedido ENG-01 do modelador): photos without a window (simulated card) of what the modeler
// delivers, so they see it in the engine before handing it in. Never touches the owner's game or port 7777.
//   vitrine ruas <folder with the T_*.png> [out]   a straight road, a crossing, sidewalks and curbs
//   vitrine modelo <file .fbx|.glb> [out]          the model on a 2 m grid, beside a 1.8 m person
//   vitrine colisao <game folder> <kit>            the kit's collision files (game/collision), as the editor makes them
// out: <folder>/vitrine or <model's folder>/vitrine. Prints the photos' paths and, for a model, its numbers.
#include "collision_mesh.h"
#include "commands.h"
#include "drawer.h"
#include "editor.h"
#include "image.h"
#include "model.h"
#include "scene.h"
#include "static_model.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

namespace {

constexpr float PI = 3.14159265f;
constexpr int WIDTH = 960, HEIGHT = 540;
// The game's daylight (Fatia 1).
const char* DAYLIGHT = "environment { sky = { 0.55, 0.7, 0.85 }, fog = { 0.6, 0.72, 0.82 }, fog_start = 90, fog_end = 290, "
                       "ambient = 0.35, sun = 0.65 }\n";

View look(float x, float y, float z, float distance, float yaw, float tilt) {
    View v;
    v.target[0] = x, v.target[1] = y, v.target[2] = z, v.distance = distance, v.yaw = yaw, v.tilt = tilt;
    return v;
}

struct Shot {
    const char* name;
    View view;
};

bool shoot(Video& video, const World& w, const std::vector<DrawItem>& scene, const std::vector<Shot>& shots, const std::string& out) {
    std::filesystem::create_directories(out);
    for (const Shot& s : shots) {
        const std::string path = out + "/" + s.name + ".png";
        if (!save_png(path, video.photo(WIDTH, HEIGHT, s.view, scene, build_lighting(w))))
            return std::printf("erro: nao consegui gravar %s\n", path.c_str()), false;
        std::printf("foto: %s\n", path.c_str());
    }
    return true;
}

int roads(const std::string& folder, const std::string& out) {
    for (const char* name : {"T_Road_Asphalt_A", "T_Road_Dirt", "T_Sidewalk_Blocks", "T_Curb"}) {
        if (!std::filesystem::exists(folder + "/" + name + "_R.png")) std::printf("sem %s_R.png (sem brilho)\n", name);
        if (!std::filesystem::exists(folder + "/" + name + ".png")) std::printf("falta %s.png (fica a cor lisa)\n", name);
    }
    Game j;
    j.scripts.run_text(std::string(DAYLIGHT) +
                           "terrain { seed = 5, size = 512, chunk = 64, height = 2, load_radius = 160, flat_radius = 200, flat_blend = 240 }",
                       "vitrine.lua", j.world);
    j.world.loading = false;
    update_terrain(j.world, true);
    Editor e;  // a crossing: one road along x, one along z
    e.toggle(j.world);
    for (const char* c : {"road_new street 8 -90 0", "road_add road_001 90 0", "road_new street 8 0 -90", "road_add road_002 0 90"})
        if (EditResult r = e.run(c, j.world); !r.ok) return std::printf("erro na cena: %s\n", r.message.c_str()), 1;
    Video video(Video::Mode::test);
    load_engine_shaders(video);
    Drawer drawer(video, "");
    drawer.terrain.roads_folder = folder, drawer.wait_for_terrain = true;
    const std::vector<DrawItem> scene = drawer.scene(video, j.world);
    if (!drawer.models.notes.empty()) std::printf("%s", drawer.models.notes.c_str());
    const float y = float(terrain_height(j.world.terrain, -30, 0));
    return shoot(video, j.world, scene,
                 {{"rua_olhos_5m", look(-30, y + 1.2f, 0, 5, -PI / 2, 0.08f)},
                  {"calcada_perto", look(-30, y + 0.3f, 6, 4, -PI / 2 + 0.6f, 0.55f)},
                  {"meio_fio", look(-30, y + 0.1f, 4, 2.5f, PI, 0.3f)},
                  {"cruzamento_50m", look(0, y, 0, 50, 0.6f, 0.9f)}},
                 out)
               ? 0
               : 1;
}

int model(const std::string& file, const std::string& out) {
    const bool fbx = file.size() > 4 && file.substr(file.size() - 4) == ".fbx";
    std::vector<ModelPart> parts;
    try {
        if (fbx) parts = load_fbx_parts(file);
        else parts.push_back({load_glb(file), ""});
    } catch (const std::exception& e) {
        return std::printf("erro ao carregar: %s\n", e.what()), 1;
    }
    float low[3] = {1e30f, 1e30f, 1e30f}, high[3] = {-1e30f, -1e30f, -1e30f};
    size_t triangles = 0;
    for (const ModelPart& p : parts) {
        triangles += p.mesh.indices.size() / 3;
        for (const Vertex& v : p.mesh.vertices)
            for (int i = 0; i < 3; i++) low[i] = std::min(low[i], v.pos[i]), high[i] = std::max(high[i], v.pos[i]);
    }
    if (!triangles) return std::printf("erro: o modelo nao tem triangulos\n"), 1;
    const float size[3] = {high[0] - low[0], high[1] - low[1], high[2] - low[2]};
    std::printf("triangulos %zu; caixa x %.2f y %.2f z %.2f m\n", triangles, size[0], size[1], size[2]);
    std::printf("pivo: base em y = %.3f (0 = no chao); meio da base a x %.3f z %.3f do pivo\n", low[1],
                (low[0] + high[0]) / 2, (low[2] + high[2]) / 2);
    std::string textures;
    for (const ModelPart& p : parts) {
        if (!p.texture.empty()) textures += " " + std::filesystem::path(p.texture).filename().string();
        if (!p.normal.empty()) textures += " (relevo " + std::filesystem::path(p.normal).filename().string() + ")";
        if (!p.rough.empty()) textures += " (brilho " + std::filesystem::path(p.rough).filename().string() + ")";
    }
    std::printf("materiais %zu; texturas de cor:%s\n", parts.size(), textures.empty() ? " nenhuma (so a cor do material)" : textures.c_str());
    if (!fbx) std::printf("aviso: de .glb a engine ainda le so a cor do material, nao a textura (use .fbx para textura)\n");

    Game j;
    j.scripts.run_text(DAYLIGHT, "vitrine.lua", j.world);
    Video video(Video::Mode::test);
    load_engine_shaders(video);
    Drawer drawer(video, "");
    std::vector<DrawItem> scene;
    const float upright[4] = {0, 0, 0, 1}, origin[3] = {0, 0, 0};
    for (ModelPart& p : parts) {
        for (const auto& [file, slot] : {std::pair{p.texture, &p.mesh.texture}, std::pair{p.normal, &p.mesh.normal_map},
                                        std::pair{p.rough, &p.mesh.rough_map}}) {
            if (file.empty()) continue;
            const Image img = read_png(file);
            if (img.rgba.empty()) std::printf("textura ilegivel: %s\n", file.c_str());
            else *slot = video.upload_texture(img);
        }
        DrawItem d;
        d.mesh = video.upload(p.mesh), d.model = Mat4::object(origin, upright, 1);
        scene.push_back(d);
    }
    auto box = [&](float x, float y, float z, float hx, float hy, float hz, float r, float g, float b) {
        DrawItem d;
        const float at[3] = {x, y, z};
        Mat4 sides;
        sides.m[0] = hx, sides.m[5] = hy, sides.m[10] = hz;
        d.mesh = drawer.meshes.cube, d.model = Mat4::object(at, upright, 1) * sides;
        d.color[0] = r, d.color[1] = g, d.color[2] = b;
        scene.push_back(d);
    };
    box(0, -0.5f, 0, 60, 0.5f, 60, 0.42f, 0.44f, 0.4f);  // the floor (top at y = 0)
    for (int k = -10; k <= 10; k++) {  // the 2 m grid (building pieces sit on it), the lines through the pivot darker
        const float tone = k == 0 ? 0.15f : 0.3f;
        box(float(k * 2), 0.002f, 0, 0.015f, 0.002f, 20, tone, tone, tone);
        box(0, 0.002f, float(k * 2), 20, 0.002f, 0.015f, tone, tone, tone);
    }
    DrawItem person;  // the reference: a 1.8 m capsule beside the model
    const float stand[3] = {low[0] - 1.0f, 0.9f, (low[2] + high[2]) / 2};
    person.mesh = drawer.meshes.capsule, person.model = Mat4::object(stand, upright, 0.9f);
    person.color[0] = 0.85f, person.color[1] = 0.75f, person.color[2] = 0.45f;
    scene.push_back(person);
    const float cx = (low[0] + high[0]) / 2, cy = size[1] / 2, cz = (low[2] + high[2]) / 2;
    const float near = std::max(5.0f, 1.6f * std::max({size[0], size[1], size[2]}));
    return shoot(video, j.world, scene,
                 {{"frente", look(cx, cy, cz, near, PI, 0.15f)},  // from -Z: where signs and lights face
                  {"lado", look(cx, cy, cz, near, PI / 2, 0.15f)},
                  {"tres_quartos", look(cx, cy, cz, near, 0.75f * PI, 0.35f)},
                  {"contra_o_sol", look(cx, cy, cz, near, -2.56f, 0.6f)},  // facing the sun: where the shine (_R) shows
                  {"longe_50m", look(cx, cy, cz, 50, 0.75f * PI, 0.3f)}},
                 out)
               ? 0
               : 1;
}

}  // namespace

// The collision files of every piece of a kit, as the editor makes them (a file written by hand stays).
int collisions(const std::string& game, const std::string& kit) {
    World w;
    w.folder = game;
    Kit k;
    k.name = k.folder = kit;
    w.kits[kit] = k;
    ModelCache models(game + "/../assets");
    std::vector<std::string> pieces;
    for (const auto& f : std::filesystem::directory_iterator(game + "/../assets/" + kit))
        if (f.path().extension() == ".fbx") pieces.push_back(kit + "/" + f.path().stem().string());
    std::sort(pieces.begin(), pieces.end());
    for (const std::string& p : pieces) {
        bool made = false;
        const std::string note = models.refresh_collisions(w, {p}, false, made);
        const CollisionMesh* c = collision_for(w, p);
        std::printf("%s%s: %zu caixas %s\n", p.c_str(), made ? "" : " (ja tinha)", c ? c->boxes.size() / 6 : 0, note.c_str());
    }
    return 0;
}

int main(int argc, char** argv) {
    const std::string what = argc > 2 ? argv[1] : "", target = argc > 2 ? argv[2] : "";
    if (what == "ruas") return roads(target, argc > 3 ? argv[3] : target + "/vitrine");
    if (what == "modelo") {
        const std::string folder = std::filesystem::path(target).parent_path().string();
        return model(target, argc > 3 ? argv[3] : (folder.empty() ? "." : folder) + "/vitrine");
    }
    if (what == "colisao" && argc > 3) return collisions(target, argv[3]);
    std::printf("uso: vitrine colisao <pasta game> <kit>\n      vitrine ruas <pasta com os T_*.png> [saida]\n      vitrine modelo <arquivo .fbx|.glb> [saida]\n");
    return 1;
}
