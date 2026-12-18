// Loads a game: the rules from its folder; the place (placed.lua, terrain/, roads/, patrols/) from the map's folder.
#include "base_file.h"
#include "base_slots.h"
#include "fence.h"
#include "commands.h"
#include "collision_mesh.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

std::string read_text_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("arquivo nao encontrado: " + path);
    std::stringstream ss;
    ss << f.rdbuf();
    std::string text = ss.str();
    // Windows line ends (\r\n) become \n: Notepad edits don't change the level fingerprint.
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return text;
}

std::string map_folder(const std::string& folder, const std::string& map) { return map.empty() ? folder : folder + "/maps/" + map; }

std::string used_file(const World& w, const std::string& name) {
    const std::string own = w.map_folder + "/" + name + ".lua";
    return !w.map_folder.empty() && std::filesystem::exists(own) ? own : w.folder + "/" + name + ".lua";
}

namespace {

uint64_t fingerprint_text(uint64_t h, const std::string& s) {
    for (unsigned char c : s) h = (h ^ c) * 1099511628211ull;
    return h;
}

}  // namespace

void load(Game& j, const std::string& folder, const std::string& map, const std::string& base) {
    j.folder = folder, j.map = map;
    j.world.folder = folder;
    const std::string here = j.world.map_folder = map_folder(folder, map);
    if (!std::filesystem::is_directory(here)) throw std::runtime_error("o mapa '" + map + "' nao existe (pasta " + here + ")");
    // tuning.lua (optional): numbers the owner changes; loaded first so other files see them.
    const std::string tuning_path = folder + "/tuning.lua";
    std::string tuning = std::filesystem::exists(tuning_path) ? read_text_file(tuning_path) : "";
    std::string behaviors = read_text_file(folder + "/behaviors.lua");
    std::string level = read_text_file(folder + "/level.lua");
    // placed.lua (optional): what the editor placed and adjusted; after the level, whose archetypes it uses.
    const std::string placed_path = here + "/placed.lua";
    std::string placed = std::filesystem::exists(placed_path) ? read_text_file(placed_path) : "";
    j.recording.level = fingerprint_text(fingerprint_text(1469598103934665603ull, behaviors), level);
    if (!tuning.empty()) {
        j.recording.level = fingerprint_text(j.recording.level, tuning);  // replay sabe se os ajustes mudaram
        j.scripts.run_text(tuning, "tuning.lua", j.world);
    }
    j.scripts.run_text(behaviors, "behaviors.lua", j.world);
    j.scripts.run_text(level, "level.lua", j.world);
    for (const auto& [name, text] : j.world.used) j.recording.level = fingerprint_text(j.recording.level, text);
    if (j.world.terrain.enabled && std::filesystem::is_directory(here + "/terrain")) {  // the owner's sculpting
        auto layer = std::make_shared<TerrainLayer>();
        layer->points = j.world.terrain.samples - 1;
        std::vector<std::filesystem::path> files;
        for (const auto& f : std::filesystem::directory_iterator(here + "/terrain")) files.push_back(f.path());
        std::sort(files.begin(), files.end());  // the same order everywhere (fingerprint)
        for (const auto& path : files) {
            TileKey k;
            if (!tile_of(path.filename().string(), k)) continue;
            const std::string text = read_text_file(path.string());
            auto t = std::make_shared<TerrainTile>();
            if (const std::string problem = read_tile(text, layer->points, *t); !problem.empty())
                throw std::runtime_error(path.string() + ": " + problem);
            t->version = uint32_t(layer->tiles.size() + 1);
            layer->tiles[k] = t;
            j.recording.level = fingerprint_text(j.recording.level, text);
        }
        if (!layer->tiles.empty()) j.world.terrain.layer = layer;
    }
    if (j.world.terrain.enabled && std::filesystem::is_directory(here + "/roads")) {  // roads drawn in the editor
        std::vector<std::filesystem::path> files;
        for (const auto& f : std::filesystem::directory_iterator(here + "/roads"))
            if (f.path().extension() == ".road") files.push_back(f.path());
        std::sort(files.begin(), files.end());  // the order the roads are built in (a later one on top)
        std::vector<Road> roads;
        for (const auto& path : files) {
            const std::string text = read_text_file(path.string());
            Road r;
            r.name = path.stem().string();
            if (const std::string problem = read_road(text, r); !problem.empty()) throw std::runtime_error(path.string() + ": " + problem);
            roads.push_back(r);
            j.recording.level = fingerprint_text(j.recording.level, text);
        }
        set_roads(j.world, roads);
    }
    if (std::filesystem::is_directory(here + "/patrols")) {  // soldiers' routes drawn in the editor
        std::vector<std::filesystem::path> files;
        for (const auto& f : std::filesystem::directory_iterator(here + "/patrols"))
            if (f.path().extension() == ".patrol") files.push_back(f.path());
        std::sort(files.begin(), files.end());  // the soldiers are made in name order
        for (const auto& path : files) {
            const std::string text = read_text_file(path.string());
            Patrol p;
            p.name = path.stem().string();
            if (const std::string problem = read_patrol(text, p); !problem.empty()) throw std::runtime_error(path.string() + ": " + problem);
            j.world.patrols.push_back(p);
            j.recording.level = fingerprint_text(j.recording.level, text);
        }
    }
    if (!placed.empty()) {
        j.recording.level = fingerprint_text(j.recording.level, placed);
        j.scripts.run_text(placed, "placed.lua", j.world);
    }
    const std::string base_name = base.empty() ? current_base(here) : base;  // the lot's base (base_file.h, base_slots.h)
    if (const std::string path = base_path(here, base_name); !path.empty()) {
        const std::string text = read_text_file(path);
        BaseFile b;
        std::string problem = read_base(text, b);
        if (problem.empty()) problem = put_base(j.world, b);
        if (!problem.empty()) throw std::runtime_error(path + ": " + problem);
        j.world.base.name = base_name;
        j.recording.level = fingerprint_text(j.recording.level, text);
    } else if (!base.empty()) {
        throw std::runtime_error("o mapa '" + map + "' nao tem a base '" + base + "'");
    }
    if (!placed.empty() || j.world.base.on) {
        set_fences(j.world, j.world.fences);
        for (const auto& [name, c] : j.world.collisions)  // the replay knows if a collision file changed
            j.recording.level = fingerprint_text(j.recording.level, write_collision(*c, name));
    }
    sync_patrol_soldiers(j.world);  // one soldier per route (patrols{} of the level)
    j.world.loading = false;
    update_terrain(j.world, true);
    build_navigation(j.world);
    j.world.events.add(0, "fase carregada: " + std::to_string(j.world.state.objects.size()) + " objetos");
}
