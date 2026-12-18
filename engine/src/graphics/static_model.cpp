#include "static_model.h"
#include "fbx_import.h"
#include <cmath>
#include <filesystem>

namespace {

namespace fs = std::filesystem;

// A texture the file points to, looked for by its file name next to the .fbx (or in a Textures folder there):
// the path written in the file is usually the author's machine.
std::string found_file(const ufbx_texture* t, const fs::path& folder) {
    if (!t) return "";
    for (const ufbx_string& s : {t->relative_filename, t->filename}) {
        if (!s.length) continue;
        std::string raw(s.data, s.length);
        for (char& c : raw)
            if (c == '\\') c = '/';
        const fs::path name = fs::path(raw).filename();
        for (const fs::path& at : {folder / name, folder / "Textures" / name})
            if (fs::exists(at)) return at.string();
    }
    return "";
}

std::string texture_file(const ufbx_material* m, const fs::path& folder) {
    return found_file(m->pbr.base_color.texture ? m->pbr.base_color.texture : m->fbx.diffuse_color.texture, folder);
}

// A map that goes with the color image: the one the material points to ('pointed'), or one named after the
// color image, next to it, .png or .jpg: X_<short> (X_N, X_R), or X_Albedo / X_BaseColor / X_Color / X_Diffuse ->
// X_<long> (X_Normal, X_Roughness).
std::string map_file(const ufbx_texture* pointed, const fs::path& folder, const std::string& color, const char* short_end,
                     const char* long_end) {
    if (std::string f = found_file(pointed, folder); !f.empty()) return f;
    if (color.empty()) return "";
    const fs::path c(color);
    const std::string stem = c.stem().string();
    std::vector<std::string> names = {stem + short_end};
    for (const std::string end : {"_Albedo", "_BaseColor", "_Color", "_Diffuse"})
        if (stem.size() > end.size() && stem.compare(stem.size() - end.size(), std::string::npos, end) == 0)
            names.push_back(stem.substr(0, stem.size() - end.size()) + long_end);
    for (const std::string& n : names)
        for (const char* ext : {".png", ".jpg"})
            if (fs::exists(c.parent_path() / (n + ext))) return (c.parent_path() / (n + ext)).string();
    return "";
}

}  // namespace

CollisionMesh collision_of(const std::vector<ModelPart>& parts) {
    std::vector<float> points;
    std::vector<uint32_t> triangles;
    for (const ModelPart& p : parts) {
        const uint32_t first = uint32_t(points.size() / 3);
        for (const Vertex& v : p.mesh.vertices) points.insert(points.end(), {v.pos[0], v.pos[1], v.pos[2]});
        for (uint32_t i : p.mesh.indices) triangles.push_back(first + i);
    }
    return weld(points, triangles);
}

std::vector<ModelPart> load_fbx_parts(const std::string& path) {
    FbxScene s = open_fbx(path);
    const fs::path folder = fs::path(path).parent_path();
    std::vector<ModelPart> parts;
    for (size_t i = 0; i < s->meshes.count; i++) {
        const ufbx_mesh* mesh = s->meshes.data[i];
        std::vector<uint32_t> tri(mesh->max_face_triangles * 3);
        for (size_t inst = 0; inst < mesh->instances.count; inst++) {
            const ufbx_node* node = mesh->instances.data[inst];
            for (size_t k = 0; k < mesh->material_parts.count; k++) {
                const ufbx_mesh_part& mp = mesh->material_parts.data[k];
                const ufbx_material* mat = mp.index < mesh->materials.count ? mesh->materials.data[mp.index] : nullptr;
                ModelPart part;
                float base[3] = {0.8f, 0.8f, 0.8f};
                if (mat) {
                    part.material = std::string(mat->name.data, mat->name.length);
                    part.texture = texture_file(mat, folder);
                    const ufbx_texture* bump = mat->pbr.normal_map.texture ? mat->pbr.normal_map.texture : mat->fbx.normal_map.texture;
                    part.normal = map_file(bump, folder, part.texture, "_N", "_Normal");
                    part.rough = map_file(mat->pbr.roughness.texture, folder, part.texture, "_R", "_Roughness");
                    const ufbx_material_map& bc = mat->pbr.base_color;
                    if (bc.has_value) base[0] = float(bc.value_vec4.x), base[1] = float(bc.value_vec4.y), base[2] = float(bc.value_vec4.z);
                }
                if (!part.texture.empty()) base[0] = base[1] = base[2] = 1;  // the image brings the color
                for (size_t f = 0; f < mp.face_indices.count; f++) {
                    const uint32_t n = ufbx_triangulate_face(tri.data(), tri.size(), mesh, mesh->faces.data[mp.face_indices.data[f]]);
                    for (uint32_t c = 0; c < n * 3; c++) {
                        const uint32_t idx = tri[c];
                        Vertex v;
                        ufbx_vec3 p = ufbx_get_vertex_vec3(&mesh->vertex_position, idx);
                        ufbx_vec3 nr = ufbx_get_vertex_vec3(&mesh->vertex_normal, idx);
                        p = ufbx_transform_position(&node->geometry_to_world, p);
                        nr = ufbx_transform_direction(&node->geometry_to_world, nr);
                        const float len = float(std::sqrt(nr.x * nr.x + nr.y * nr.y + nr.z * nr.z)) + 1e-9f;
                        v.pos[0] = float(p.x), v.pos[1] = float(p.y), v.pos[2] = float(p.z);
                        v.normal[0] = float(nr.x) / len, v.normal[1] = float(nr.y) / len, v.normal[2] = float(nr.z) / len;
                        for (int q = 0; q < 3; q++) v.color[q] = base[q];
                        if (mesh->vertex_uv.exists) {
                            const ufbx_vec2 uv = ufbx_get_vertex_vec2(&mesh->vertex_uv, idx);
                            v.uv[0] = float(uv.x), v.uv[1] = 1 - float(uv.y);  // FBX: v up; images: rows from the top
                        }
                        part.mesh.indices.push_back(uint32_t(part.mesh.vertices.size()));
                        part.mesh.vertices.push_back(v);
                    }
                }
                if (!part.mesh.vertices.empty()) parts.push_back(std::move(part));
            }
        }
    }
    if (parts.empty()) throw std::runtime_error(path + ": nenhuma malha");
    return parts;
}
