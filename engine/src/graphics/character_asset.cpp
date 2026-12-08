// FBX (ufbx) -> skeleton, skinned mesh and animations (ozz-animation). Only this file sees ufbx and the
// ozz offline builders.
#include "character_asset.h"
#include "image.h"
#include "ozz/animation/offline/animation_builder.h"
#include "ozz/animation/offline/raw_animation.h"
#include "ozz/animation/offline/raw_skeleton.h"
#include "ozz/animation/offline/skeleton_builder.h"
#include "ozz/animation/runtime/animation.h"
#include "ozz/animation/runtime/skeleton.h"
#include "ufbx.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

CharacterAsset::CharacterAsset() = default;
CharacterAsset::~CharacterAsset() = default;
CharacterAsset::CharacterAsset(CharacterAsset&&) noexcept = default;

namespace {

using Scene = std::unique_ptr<ufbx_scene, decltype(&ufbx_free_scene)>;

Scene open(const std::string& path) {
    ufbx_load_opts o{};
    o.target_axes = ufbx_axes_right_handed_y_up;
    o.target_unit_meters = 1.0f;
    o.space_conversion = UFBX_SPACE_CONVERSION_MODIFY_GEOMETRY;  // meters everywhere, no scaled root
    ufbx_error e;
    ufbx_scene* s = ufbx_load_file(path.c_str(), &o, &e);
    if (!s) throw std::runtime_error(path + ": " + e.description.data);
    return Scene(s, &ufbx_free_scene);
}

ozz::math::Transform to_ozz(const ufbx_transform& t) {
    ozz::math::Transform r;
    r.translation = {float(t.translation.x), float(t.translation.y), float(t.translation.z)};
    r.rotation = {float(t.rotation.x), float(t.rotation.y), float(t.rotation.z), float(t.rotation.w)};
    r.scale = {float(t.scale.x), float(t.scale.y), float(t.scale.z)};
    return r;
}

std::array<float, 16> to_cols(const ufbx_matrix& m) {
    return {float(m.m00), float(m.m10), float(m.m20), 0, float(m.m01), float(m.m11), float(m.m21), 0,
            float(m.m02), float(m.m12), float(m.m22), 0, float(m.m03), float(m.m13), float(m.m23), 1};
}

// Skeleton root: the topmost bone. Its transform includes the (static) parents above it.
const ufbx_node* root_bone(const ufbx_scene* s) {
    for (size_t i = 0; i < s->nodes.count; i++) {
        const ufbx_node* n = s->nodes.data[i];
        if (n->bone && !(n->parent && n->parent->bone)) return n;
    }
    throw std::runtime_error("o modelo nao tem esqueleto (ossos)");
}

ufbx_transform root_local(const ufbx_node* root, const ufbx_transform& local) {
    if (!root->parent) return local;
    const ufbx_matrix l = ufbx_transform_to_matrix(&local), w = ufbx_matrix_mul(&root->parent->node_to_world, &l);
    return ufbx_matrix_to_transform(&w);
}

void add_joint(const ufbx_node* n, bool is_root, ozz::animation::offline::RawSkeleton::Joint& j) {
    j.name = n->name.data;
    j.transform = to_ozz(is_root ? root_local(n, n->local_transform) : n->local_transform);
    for (size_t i = 0; i < n->children.count; i++)
        if (n->children.data[i]->bone) add_joint(n->children.data[i], false, j.children.emplace_back());
}

}  // namespace

CharacterAsset load_character(const std::string& path) {
    Scene s = open(path);
    CharacterAsset c;
    ozz::animation::offline::RawSkeleton raw;
    add_joint(root_bone(s.get()), true, raw.roots.emplace_back());
    c.skeleton = ozz::animation::offline::SkeletonBuilder()(raw);
    if (!c.skeleton) throw std::runtime_error(path + ": esqueleto recusado pelo ozz");
    auto joint_index = [&](const char* name) {
        const auto names = c.skeleton->joint_names();
        for (size_t i = 0; i < names.size(); i++)
            if (std::string(names[i]) == name) return int(i);
        return -1;
    };

    const ufbx_mesh* mesh = nullptr;
    for (size_t i = 0; i < s->meshes.count && !mesh; i++)
        if (s->meshes.data[i]->skin_deformers.count) mesh = s->meshes.data[i];
    if (!mesh) throw std::runtime_error(path + ": nenhuma malha com pele (ossos)");
    const ufbx_skin_deformer* skin = mesh->skin_deformers.data[0];
    for (size_t k = 0; k < skin->clusters.count; k++) {
        const ufbx_skin_cluster* cl = skin->clusters.data[k];
        const int j = cl->bone_node ? joint_index(cl->bone_node->name.data) : -1;
        if (j < 0) throw std::runtime_error(path + ": osso da pele fora do esqueleto");
        c.skin_joint.push_back(j);
        c.inverse_bind.push_back(to_cols(cl->geometry_to_bone));
    }
    std::vector<uint32_t> tri(mesh->max_face_triangles * 3);
    float low = 1e9f, high = -1e9f;
    for (size_t f = 0; f < mesh->faces.count; f++) {
        const uint32_t n = ufbx_triangulate_face(tri.data(), tri.size(), mesh, mesh->faces.data[f]);
        for (uint32_t k = 0; k < n * 3; k++) {
            const uint32_t idx = tri[k], vert = mesh->vertex_indices.data[idx];
            SkinnedVertex v{};
            const ufbx_vec3 p = ufbx_get_vertex_vec3(&mesh->vertex_position, idx), nr = ufbx_get_vertex_vec3(&mesh->vertex_normal, idx);
            v.pos[0] = float(p.x), v.pos[1] = float(p.y), v.pos[2] = float(p.z);
            v.normal[0] = float(nr.x), v.normal[1] = float(nr.y), v.normal[2] = float(nr.z);
            if (mesh->vertex_uv.exists) {
                const ufbx_vec2 uv = ufbx_get_vertex_vec2(&mesh->vertex_uv, idx);
                v.uv[0] = float(uv.x), v.uv[1] = 1 - float(uv.y);  // FBX: v up; images: rows from the top
            }
            // The 4 strongest bones, weights adding up to 1.
            const ufbx_skin_vertex& sv = skin->vertices.data[vert];
            std::vector<std::pair<float, uint32_t>> w;
            for (uint32_t i = 0; i < sv.num_weights; i++) {
                const ufbx_skin_weight& sw = skin->weights.data[sv.weight_begin + i];
                w.push_back({float(sw.weight), sw.cluster_index});
            }
            std::sort(w.begin(), w.end(), [](auto a, auto b) { return a.first > b.first; });
            float sum = 0;
            for (size_t i = 0; i < w.size() && i < 4; i++) sum += w[i].first;
            for (size_t i = 0; i < w.size() && i < 4 && sum > 0; i++) v.joints[i] = uint16_t(w[i].second), v.weights[i] = w[i].first / sum;
            const ufbx_vec3 placed = mesh->instances.count ? ufbx_transform_position(&mesh->instances.data[0]->geometry_to_world, p) : p;
            low = std::min(low, float(placed.y)), high = std::max(high, float(placed.y));  // height as placed in the file
            c.indices.push_back(uint32_t(c.vertices.size()));
            c.vertices.push_back(v);
        }
    }
    c.height = high - low;
    return c;
}

void load_clip(CharacterAsset& c, const std::string& clip, const std::string& path) {
    Scene s = open(path);
    if (!s->anim_stacks.count) throw std::runtime_error(path + ": nenhuma animacao no arquivo");
    const ufbx_anim_stack* stack = s->anim_stacks.data[0];
    const double begin = stack->time_begin, duration = stack->time_end - stack->time_begin;
    if (duration <= 0) throw std::runtime_error(path + ": animacao sem duracao");
    const double fps = s->settings.frames_per_second > 0 ? s->settings.frames_per_second : 30;
    const int frames = std::max(2, int(std::lround(duration * fps)) + 1);
    ozz::animation::offline::RawAnimation raw;
    raw.duration = float(duration);
    const auto names = c.skeleton->joint_names();
    raw.tracks.resize(names.size());
    for (size_t j = 0; j < names.size(); j++) {
        const ufbx_node* n = ufbx_find_node(s.get(), names[j]);
        auto& track = raw.tracks[j];
        const bool root = j == 0;
        for (int f = 0; f < frames; f++) {
            const double t = std::min(duration, f / fps);
            ozz::math::Transform x;
            if (n) {
                const ufbx_transform local = ufbx_evaluate_transform(stack->anim, n, begin + t);
                x = to_ozz(root ? root_local(n, local) : local);
            } else {  // bone missing in the animation: keep the rest pose
                x.translation = ozz::math::Float3::zero(), x.rotation = ozz::math::Quaternion::identity(), x.scale = ozz::math::Float3::one();
            }
            if (root && f > 0) x.translation.x = track.translations[0].value.x, x.translation.z = track.translations[0].value.z;  // in place
            track.translations.push_back({float(t), x.translation});
            track.rotations.push_back({float(t), x.rotation});
            track.scales.push_back({float(t), x.scale});
        }
    }
    auto anim = ozz::animation::offline::AnimationBuilder()(raw);
    if (!anim) throw std::runtime_error(path + ": animacao recusada pelo ozz");
    c.clips[clip] = std::move(anim);
}

Mesh load_fbx_static(const std::string& path, const std::string& palette) {
    Scene s = open(path);
    Image pal;
    if (!palette.empty()) {
        pal = read_png(palette);
        if (pal.rgba.empty()) throw std::runtime_error("textura nao encontrada ou ilegivel: " + palette);
    }
    Mesh m;
    for (size_t i = 0; i < s->meshes.count; i++) {
        const ufbx_mesh* mesh = s->meshes.data[i];
        for (size_t inst = 0; inst < mesh->instances.count; inst++) {
            const ufbx_node* node = mesh->instances.data[inst];
            float base[3] = {0.8f, 0.8f, 0.8f};
            if (mesh->materials.count) {
                const ufbx_material_map& bc = mesh->materials.data[0]->pbr.base_color;
                if (bc.has_value) base[0] = float(bc.value_vec4.x), base[1] = float(bc.value_vec4.y), base[2] = float(bc.value_vec4.z);
            }
            std::vector<uint32_t> tri(mesh->max_face_triangles * 3);
            for (size_t f = 0; f < mesh->faces.count; f++) {
                const uint32_t n = ufbx_triangulate_face(tri.data(), tri.size(), mesh, mesh->faces.data[f]);
                for (uint32_t k = 0; k < n * 3; k++) {
                    const uint32_t idx = tri[k];
                    Vertex v;
                    ufbx_vec3 p = ufbx_get_vertex_vec3(&mesh->vertex_position, idx), nr = ufbx_get_vertex_vec3(&mesh->vertex_normal, idx);
                    p = ufbx_transform_position(&node->geometry_to_world, p);
                    nr = ufbx_transform_direction(&node->geometry_to_world, nr);
                    const float len = float(std::sqrt(nr.x * nr.x + nr.y * nr.y + nr.z * nr.z)) + 1e-9f;
                    v.pos[0] = float(p.x), v.pos[1] = float(p.y), v.pos[2] = float(p.z);
                    v.normal[0] = float(nr.x) / len, v.normal[1] = float(nr.y) / len, v.normal[2] = float(nr.z) / len;
                    for (int c = 0; c < 3; c++) v.color[c] = base[c];
                    if (!pal.rgba.empty() && mesh->vertex_uv.exists) {  // palette texture: color under the vertex
                        const ufbx_vec2 uv = ufbx_get_vertex_vec2(&mesh->vertex_uv, idx);
                        const int x = std::clamp(int(uv.x * pal.width), 0, pal.width - 1);
                        const int y = std::clamp(int((1 - uv.y) * pal.height), 0, pal.height - 1);
                        const unsigned char* px = &pal.rgba[(size_t(y) * size_t(pal.width) + size_t(x)) * 4];
                        for (int c = 0; c < 3; c++) v.color[c] = px[c] / 255.0f;
                    }
                    m.indices.push_back(uint32_t(m.vertices.size()));
                    m.vertices.push_back(v);
                }
            }
        }
    }
    if (m.vertices.empty()) throw std::runtime_error(path + ": nenhuma malha");
    return m;
}
