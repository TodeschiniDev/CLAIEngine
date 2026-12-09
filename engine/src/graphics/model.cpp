// Reads .glb models (cgltf 1.15, MIT). Only this file sees cgltf.
#include "model.h"
#include "character_asset.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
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

int ModelCache::mesh_for(Video& video, const World& w, const std::string& archetype) {
    auto a = w.archetypes.find(archetype);
    if (a == w.archetypes.end() || a->second.visual.empty() || !a->second.animations.empty()) return -1;  // animated: Puppets
    const std::string& file = a->second.visual;
    auto it = loaded.find(file);
    if (it != loaded.end()) return it->second;
    int mesh = -1;
    const std::string path = folder + "/" + file;
    if (std::filesystem::exists(path)) {
        try {
            const bool fbx = path.size() > 4 && path.substr(path.size() - 4) == ".fbx";
            const std::string palette = a->second.texture.empty() ? "" : folder + "/" + a->second.texture;
            const Mesh m = fbx ? load_fbx_static(path, palette) : load_glb(path);
            float low[3] = {1e30f, 1e30f, 1e30f}, high[3] = {-1e30f, -1e30f, -1e30f};
            for (const Vertex& v : m.vertices)
                for (int i = 0; i < 3; i++) low[i] = std::min(low[i], v.pos[i]), high[i] = std::max(high[i], v.pos[i]);
            if (!m.vertices.empty())
                sizes[file] = {(high[0] - low[0]) / 2, (high[1] - low[1]) / 2, (high[2] - low[2]) / 2};
            mesh = video.upload(m);
        } catch (const std::exception& e) {
            notes += std::string("modelo nao usado (fica a blocagem): ") + e.what() + "\n";
        }
    }
    loaded[file] = mesh;
    return mesh;
}

bool ModelCache::half_size(Video& video, const World& w, const std::string& archetype, float half[3]) {
    if (mesh_for(video, w, archetype) < 0) return false;
    const Archetype& a = w.archetypes.at(archetype);
    auto it = sizes.find(a.visual);
    if (it == sizes.end()) return false;
    for (int i = 0; i < 3; i++) half[i] = it->second[size_t(i)] * float(a.scale);
    return true;
}

std::string assets_folder(const std::string& game_folder) {
    if (const char* env = std::getenv("CLAI_ASSETS"); env && *env) return env;
    return game_folder + "/../assets";
}
