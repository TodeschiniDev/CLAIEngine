// Reads .glb models (cgltf 1.15, MIT). Only this file sees cgltf.
#include "model.h"
#include "character_asset.h"
#include "image.h"
#include "editing.h"
#include "static_model.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>

#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

namespace {

using Gltf = std::unique_ptr<cgltf_data, decltype(&cgltf_free)>;

void read3(const cgltf_accessor* a, cgltf_size i, float* out) {
    float v[4] = {1, 1, 1, 1};
    cgltf_accessor_read_float(a, i, v, 4);
    out[0] = v[0], out[1] = v[1], out[2] = v[2];
}

void add_primitive(const cgltf_primitive& p, const float world[16], const std::string& name, Mesh& m) {
    if (p.type != cgltf_primitive_type_triangles)
        throw std::runtime_error(name + ": so triangulos sao aceitos (exporte com 'triangular')");
    const cgltf_accessor *pos = nullptr, *nor = nullptr, *col = nullptr;
    for (cgltf_size i = 0; i < p.attributes_count; i++) {
        const cgltf_attribute& a = p.attributes[i];
        if (a.type == cgltf_attribute_type_position) pos = a.data;
        if (a.type == cgltf_attribute_type_normal) nor = a.data;
        if (a.type == cgltf_attribute_type_color && a.index == 0) col = a.data;
    }
    if (!pos) throw std::runtime_error(name + ": malha sem POSITION");
    if (!nor) throw std::runtime_error(name + ": malha sem NORMAL (exporte com normais)");
    float base[3] = {1, 1, 1};
    if (p.material && p.material->has_pbr_metallic_roughness)
        for (int k = 0; k < 3; k++) base[k] = p.material->pbr_metallic_roughness.base_color_factor[k];
    const uint32_t first = uint32_t(m.vertices.size());
    for (cgltf_size i = 0; i < pos->count; i++) {
        Vertex v;
        float l[3], n[3];
        read3(pos, i, l);
        read3(nor, i, n);
        for (int r = 0; r < 3; r++) {  // glTF matrix: column by column
            v.pos[r] = world[r] * l[0] + world[4 + r] * l[1] + world[8 + r] * l[2] + world[12 + r];
            v.normal[r] = world[r] * n[0] + world[4 + r] * n[1] + world[8 + r] * n[2];
        }
        if (col) read3(col, i, v.color);
        else v.color[0] = base[0], v.color[1] = base[1], v.color[2] = base[2];
        m.vertices.push_back(v);
    }
    if (p.indices)
        for (cgltf_size i = 0; i < p.indices->count; i++) m.indices.push_back(first + uint32_t(cgltf_accessor_read_index(p.indices, i)));
    else
        for (cgltf_size i = 0; i < pos->count; i++) m.indices.push_back(first + uint32_t(i));
}

}  // namespace

Mesh load_glb(const std::string& path) {
    cgltf_options options{};
    cgltf_data* raw = nullptr;
    cgltf_result r = cgltf_parse_file(&options, path.c_str(), &raw);
    Gltf data(raw, &cgltf_free);
    if (r == cgltf_result_file_not_found) throw std::runtime_error("arquivo nao encontrado: " + path);
    if (r != cgltf_result_success) throw std::runtime_error(path + " nao e um glTF valido (erro " + std::to_string(r) + ")");
    if (cgltf_load_buffers(&options, raw, path.c_str()) != cgltf_result_success)
        throw std::runtime_error(path + ": dados da malha (buffers) nao encontrados");
    Mesh m;
    for (cgltf_size i = 0; i < raw->nodes_count; i++) {
        const cgltf_node& node = raw->nodes[i];
        if (!node.mesh) continue;
        float world[16];
        cgltf_node_transform_world(&node, world);
        const std::string name = node.name ? node.name : "no " + std::to_string(i);
        for (cgltf_size k = 0; k < node.mesh->primitives_count; k++) add_primitive(node.mesh->primitives[k], world, name, m);
    }
    if (m.indices.empty()) throw std::runtime_error(path + ": nenhuma malha na cena");
    return m;
}

int ModelCache::texture_for(Video& video, const std::string& image) {
    if (image.empty()) return -1;
    auto it = textures.find(image);
    if (it != textures.end()) return it->second;
    const Image img = read_png(image);
    if (img.rgba.empty()) notes += "textura ilegivel (fica a cor do material): " + image + "\n";
    return textures[image] = img.rgba.empty() ? -1 : video.upload_texture(img);
}

int ModelCache::block_for(Video& video, const World& w, const std::string& archetype) {
    auto it = blocks.find(archetype);
    if (it != blocks.end()) return it->second;
    int& mesh = blocks[archetype];
    mesh = -1;
    auto a = w.archetypes.find(archetype);
    if (a == w.archetypes.end() || a->second.texture.empty() || !a->second.visual.empty()) return mesh;
    const std::filesystem::path image = folder + "/" + a->second.texture;
    if (!std::filesystem::exists(image)) return mesh;
    auto map = [&](const char* end) {  // X_N, X_R next to it
        const std::filesystem::path p = image.parent_path() / (image.stem().string() + end + image.extension().string());
        return std::filesystem::exists(p) ? texture_for(video, p.string()) : -1;
    };
    Mesh m = cube();
    m.texture = texture_for(video, image.string());
    if (m.texture < 0) return mesh;
    m.normal_map = map("_N"), m.rough_map = map("_R");
    m.tile[0] = float(a->second.tile[0]), m.tile[1] = float(a->second.tile[1]);
    return mesh = video.upload(m);
}

const std::vector<int>& ModelCache::parts_for(Video& video, const World& w, const std::string& archetype) {
    static const std::vector<int> none;
    auto a = w.archetypes.find(archetype);
    return a == w.archetypes.end() ? none : parts_of(video, a->second);
}

const std::vector<int>& ModelCache::parts_of(Video& video, const Archetype& a) {
    static const std::vector<int> none;
    if (a.visual.empty() || !a.animations.empty()) return none;  // animated: Puppets
    const std::string& file = a.visual;
    auto it = loaded.find(file);
    if (it != loaded.end()) return it->second;
    std::vector<int>& meshes = loaded[file];
    const std::string path = folder + "/" + file;
    if (!std::filesystem::exists(path)) return meshes;
    try {
        const bool fbx = path.size() > 4 && path.substr(path.size() - 4) == ".fbx";
        std::vector<ModelPart> parts;
        if (fbx && a.texture.empty()) {
            parts = load_fbx_parts(path);  // one part per material, each with its image
        } else {  // .glb, or an .fbx colored by a palette image (texture = "...")
            const std::string palette = a.texture.empty() ? "" : folder + "/" + a.texture;
            parts.push_back({fbx ? load_fbx_static(path, palette) : load_glb(path), ""});
        }
        float low[3] = {1e30f, 1e30f, 1e30f}, high[3] = {-1e30f, -1e30f, -1e30f};
        for (const ModelPart& p : parts)
            for (const Vertex& v : p.mesh.vertices)
                for (int i = 0; i < 3; i++) low[i] = std::min(low[i], v.pos[i]), high[i] = std::max(high[i], v.pos[i]);
        sizes[file] = {(high[0] - low[0]) / 2, (high[1] - low[1]) / 2, (high[2] - low[2]) / 2};
        middles[file] = {(high[0] + low[0]) / 2, (high[1] + low[1]) / 2, (high[2] + low[2]) / 2};
        for (ModelPart& p : parts) {
            p.mesh.texture = texture_for(video, p.texture), p.mesh.normal_map = texture_for(video, p.normal);
            p.mesh.rough_map = texture_for(video, p.rough);
            meshes.push_back(video.upload(p.mesh));
            if (p.material.rfind("Light", 0) == 0) shines[meshes.back()] = 1;
            if (p.material.rfind("Screen", 0) == 0) shines[meshes.back()] = 2;
        }
    } catch (const std::exception& e) {
        notes += std::string("modelo nao usado (fica a blocagem): ") + e.what() + "\n";
        meshes.clear();
    }
    return meshes;
}

bool ModelCache::half_size(Video& video, const World& w, const std::string& archetype, float half[3]) {
    if (parts_for(video, w, archetype).empty()) return false;
    const Archetype& a = w.archetypes.at(archetype);
    auto it = sizes.find(a.visual);
    if (it == sizes.end()) return false;
    for (int i = 0; i < 3; i++) half[i] = it->second[size_t(i)] * float(a.scale);
    return true;
}

bool ModelCache::box_of(Video& video, const Archetype& a, float middle[3], float half[3]) {
    if (parts_of(video, a).empty() || !middles.count(a.visual)) return false;
    for (int i = 0; i < 3; i++)
        middle[i] = middles[a.visual][size_t(i)] * float(a.scale), half[i] = sizes[a.visual][size_t(i)] * float(a.scale);
    return true;
}

std::string assets_folder(const std::string& game_folder) {
    if (const char* env = std::getenv("CLAI_ASSETS"); env && *env) return env;
    return game_folder + "/../assets";
}

namespace {
// The first line of an editor-made collision file: which model (its bytes) and which box rule made it.
std::string stamp(const std::string& visual, const std::string& model) {
    std::ifstream f(model, std::ios::binary);
    uint64_t h = 1469598103934665603ull;  // FNV-1a
    for (char c; f.get(c);) h = (h ^ uint8_t(c)) * 1099511628211ull;
    char b[64];
    std::snprintf(b, sizeof b, ", regra %d, modelo %016llx)", BOX_RULE, (unsigned long long)h);
    return "colisao de " + visual + " (feita pelo editor" + b;
}
}  // namespace

ModelCache::Baked ModelCache::bake_collision(World& w, const std::string& archetype, bool again) const {
    if (w.folder.empty() || !ensure_archetype(w, archetype)) return {};
    const Archetype& a = w.archetypes.at(archetype);
    const std::string out = collision_path(w.folder, archetype), model = folder + "/" + a.visual;
    const bool fbx = model.size() > 4 && model.substr(model.size() - 4) == ".fbx";
    if (!fbx || !a.animations.empty() || !std::filesystem::exists(model)) return {};
    const std::string comment = stamp(a.visual, model);
    if (std::filesystem::exists(out)) {
        std::string first;
        std::getline(std::ifstream(out, std::ios::binary), first);
        if (first.find("(feita pelo editor") == std::string::npos) return {};  // written by hand: kept
        if (!again && first == "-- " + comment) return {};                     // up to date
    }
    try {
        const auto kit = w.kits.find(archetype.substr(0, archetype.find('/')));
        const bool exact = kit != w.kits.end() && kit->second.exact;
        const CollisionMesh tri = collision_of(load_fbx_parts(model)), c = exact ? tri : fit_boxes(tri);
        std::filesystem::create_directories(std::filesystem::path(out).parent_path());
        std::ofstream(out, std::ios::binary) << write_collision(c, comment);
    } catch (const std::exception& e) {
        return {false, std::string("colisao nao feita: ") + e.what()};
    }
    return {true, ""};
}

std::string ModelCache::refresh_collisions(World& w, const std::vector<std::string>& archetypes, bool again,
                                           bool& made) const {
    std::string notes;
    std::vector<std::string> seen;
    made = false;
    for (const std::string& a : archetypes) {
        if (a.find('/') == std::string::npos || std::find(seen.begin(), seen.end(), a) != seen.end()) continue;
        seen.push_back(a);
        const Baked b = bake_collision(w, a, again);
        notes += b.note;
        made = made || b.made;
        if (b.made || !std::filesystem::exists(collision_path(w.folder, a))) w.collisions.erase(a);  // the file rules
    }
    if (made) {
        const std::vector<Placement> keep = w.placed;
        apply_placements(w, {});
        apply_placements(w, keep);
    }
    return notes;
}
