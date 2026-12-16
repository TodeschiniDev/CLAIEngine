#include "thumbnails.h"
#include "editor_ui_layout.h"
#include "image.h"
#include "editing.h"
#include "matrix.h"
#include "world.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

namespace {

// The picture's file: changes with the game, the piece, its model file (size and date), its scale and the rule.
std::string picture_path(const std::string& game, const std::string& name, const Archetype& a, const std::string& model) {
    std::error_code e;
    const auto size = std::filesystem::file_size(model, e);
    const auto when = std::filesystem::last_write_time(model, e).time_since_epoch().count();
    char extra[96];
    std::snprintf(extra, sizeof extra, "|%llu|%lld|%.4f|%d", (unsigned long long)size, (long long)when, a.scale, THUMB_RULE);
    const std::string key = std::filesystem::absolute(game, e).string() + "|" + name + "|" + a.visual + "|" + a.texture + extra;
    uint64_t h = 1469598103934665603ull;  // FNV-1a
    for (char c : key) h = (h ^ uint8_t(c)) * 1099511628211ull;
    char file[32];
    std::snprintf(file, sizeof file, "%016llx.png", (unsigned long long)h);
    return std::string(editor_settings_folder()) + "thumbs/" + file;
}

Image photograph(Video& video, ModelCache& models, const Archetype& a) {
    const std::vector<int>& parts = models.parts_of(video, a);
    float half[3], mid[3];
    if (parts.empty() || !models.box_of(video, a, mid, half)) return {};
    std::vector<DrawItem> scene;
    const float at[3] = {0, 0, 0}, still[4] = {0, 0, 0, 1};
    for (int mesh : parts) {
        DrawItem d;
        d.mesh = mesh;
        d.model = Mat4::object(at, still, float(a.scale));
        scene.push_back(d);
    }
    View view;
    std::copy(mid, mid + 3, view.target);
    view.distance = 2.3f * std::sqrt(half[0] * half[0] + half[1] * half[1] + half[2] * half[2]) + 0.2f;
    view.yaw = 0.75f, view.tilt = 0.4f;
    Lighting light;
    light.sky[0] = light.fog[0] = 0.2f, light.sky[1] = light.fog[1] = 0.21f, light.sky[2] = light.fog[2] = 0.24f;
    light.ambient_light = 0.5f;
    return video.photo(THUMB_SIZE, THUMB_SIZE, view, scene, light);
}

}  // namespace

void* Thumbnails::picture(const std::string& archetype) {
    Entry& e = entries[archetype];
    if (e.texture >= 0 && video) return video->native_texture(e.texture);
    if (!e.done && std::find(asked.begin(), asked.end(), archetype) == asked.end()) asked.push_back(archetype);
    return nullptr;
}

void* Thumbnails::file(const std::string& path, float& width, float& height) {
    const Entry& e = files[path];
    width = e.width, height = e.height;
    return e.texture >= 0 && video ? video->native_texture(e.texture) : nullptr;
}

void Thumbnails::work(Video& v, ModelCache& models, const World& w) {
    video = &v;
    for (auto& [path, e] : files) {  // one per frame
        if (e.done) continue;
        e.done = true;
        if (const Image img = read_png(path); !img.rgba.empty()) e.texture = v.upload_texture(img), e.width = float(img.width), e.height = float(img.height);
        break;
    }
    int photos = 0, loads = 0;
    while (!asked.empty() && photos < 1 && loads < 8) {
        const std::string name = asked.front();
        asked.erase(asked.begin());
        Entry& e = entries[name];
        e.done = true;
        Archetype piece;  // a kit piece not placed yet is not in the world: made here as placing would make it
        const Archetype* a = w.archetypes.count(name) ? &w.archetypes.at(name) : kit_archetype(w, name, piece) ? &piece : nullptr;
        if (!a || a->visual.empty() || !a->animations.empty()) continue;
        const std::string model = assets_folder(folder) + "/" + a->visual, path = picture_path(folder, name, *a, model);
        Image img = read_png(path);
        if (img.rgba.empty()) {
            img = photograph(v, models, *a), photos++;
            if (img.rgba.empty()) continue;
            std::error_code err;
            std::filesystem::create_directories(std::filesystem::path(path).parent_path(), err);
            save_png(path, img);
        } else {
            loads++;
        }
        e.texture = v.upload_texture(img);
    }
}
