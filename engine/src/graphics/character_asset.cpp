// FBX (ufbx) -> skeleton, skinned mesh and animations (ozz-animation). With fbx_import.h and retarget.cpp,
// the only place that sees ufbx and the ozz offline builders.
#include "character_asset.h"
#include "fbx_import.h"
#include "image.h"
#include "ozz/animation/offline/animation_builder.h"
#include "ozz/animation/offline/raw_animation.h"
#include "ozz/animation/offline/raw_skeleton.h"
#include "ozz/animation/offline/skeleton_builder.h"
#include "ozz/animation/runtime/animation.h"
#include "ozz/animation/runtime/skeleton.h"
#include "ozz/animation/runtime/skeleton_utils.h"
#include "retarget.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

CharacterAsset::CharacterAsset() = default;
CharacterAsset::~CharacterAsset() = default;
CharacterAsset::CharacterAsset(CharacterAsset&&) noexcept = default;

namespace {

using Scene = FbxScene;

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

void add_joint(const ufbx_node* n, bool is_root, ozz::animation::offline::RawSkeleton::Joint& j) {
    j.name = n->name.data;
    j.transform = to_ozz(is_root ? root_local(n, n->local_transform) : n->local_transform);
    for (size_t i = 0; i < n->children.count; i++)
        if (n->children.data[i]->bone) add_joint(n->children.data[i], false, j.children.emplace_back());
}

}  // namespace

CharacterAsset load_character(const std::string& path) {
    Scene s = open_fbx(path);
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

    // Every skinned mesh (a model can come in parts: body, joints...). Each keeps its own skin bones.
    // Material without a texture: its color goes into a small generated image ('colors') and the
    // vertices point at that pixel.
    std::vector<std::array<uint8_t, 4>> palette;
    float low = 1e9f, high = -1e9f;
    for (size_t m = 0; m < s->meshes.count; m++) {
        const ufbx_mesh* mesh = s->meshes.data[m];
        if (!mesh->skin_deformers.count) continue;
        const ufbx_skin_deformer* skin = mesh->skin_deformers.data[0];
        const uint32_t first_bone = uint32_t(c.skin_joint.size());
        for (size_t k = 0; k < skin->clusters.count; k++) {
            const ufbx_skin_cluster* cl = skin->clusters.data[k];
            const int j = cl->bone_node ? joint_index(cl->bone_node->name.data) : -1;
            if (j < 0) throw std::runtime_error(path + ": osso da pele fora do esqueleto");
            c.skin_joint.push_back(j);
            c.inverse_bind.push_back(to_cols(cl->geometry_to_bone));
        }
        std::vector<int> color_of(mesh->materials.count, -1);  // material -> palette pixel (-1 = has a texture)
        for (size_t k = 0; k < mesh->materials.count; k++) {
            const ufbx_material_map& bc = mesh->materials.data[k]->pbr.base_color;
            if (bc.texture) continue;
            auto byte = [](double v) { return uint8_t(std::clamp(v, 0.0, 1.0) * 255 + 0.5); };
            const ufbx_vec4 v = bc.has_value ? bc.value_vec4 : ufbx_vec4{0.8, 0.8, 0.8, 1};
            color_of[k] = int(palette.size());
            palette.push_back({byte(v.x), byte(v.y), byte(v.z), 255});
        }
        std::vector<uint32_t> tri(mesh->max_face_triangles * 3);
        for (size_t f = 0; f < mesh->faces.count; f++) {
            const uint32_t n = ufbx_triangulate_face(tri.data(), tri.size(), mesh, mesh->faces.data[f]);
            const size_t material = mesh->face_material.count ? mesh->face_material.data[f] : 0;
            const int color = material < color_of.size() ? color_of[material] : -1;
            for (uint32_t k = 0; k < n * 3; k++) {
                const uint32_t idx = tri[k], vert = mesh->vertex_indices.data[idx];
                SkinnedVertex v{};
                const ufbx_vec3 p = ufbx_get_vertex_vec3(&mesh->vertex_position, idx), nr = ufbx_get_vertex_vec3(&mesh->vertex_normal, idx);
                v.pos[0] = float(p.x), v.pos[1] = float(p.y), v.pos[2] = float(p.z);
                v.normal[0] = float(nr.x), v.normal[1] = float(nr.y), v.normal[2] = float(nr.z);
                if (color >= 0) {
                    v.uv[0] = -1 - float(color);  // fixed up below, once the palette size is known
                } else if (mesh->vertex_uv.exists) {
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
                for (size_t i = 0; i < w.size() && i < 4 && sum > 0; i++)
                    v.joints[i] = uint16_t(first_bone + w[i].second), v.weights[i] = w[i].first / sum;
                const ufbx_vec3 placed = mesh->instances.count ? ufbx_transform_position(&mesh->instances.data[0]->geometry_to_world, p) : p;
                low = std::min(low, float(placed.y)), high = std::max(high, float(placed.y));  // height as placed in the file
                c.indices.push_back(uint32_t(c.vertices.size()));
                c.vertices.push_back(v);
            }
        }
    }
    if (c.vertices.empty()) throw std::runtime_error(path + ": nenhuma malha com pele (ossos)");
    if (!palette.empty()) {  // one square per material color, in a row (squares: smaller mipmaps keep the colors apart)
        const int side = 32;
        c.colors.width = side * int(palette.size()), c.colors.height = side;
        for (int y = 0; y < side; y++)
            for (const auto& px : palette)
                for (int x = 0; x < side; x++) c.colors.rgba.insert(c.colors.rgba.end(), px.begin(), px.end());
        for (SkinnedVertex& v : c.vertices)
            if (v.uv[0] < 0) v.uv[0] = (-1 - v.uv[0] + 0.5f) / float(palette.size()), v.uv[1] = 0.5f;
    }
    c.height = high - low;
    return c;
}

void load_clip(CharacterAsset& c, const std::string& clip, const std::string& path) {
    Scene s = open_fbx(path);
    if (!s->anim_stacks.count) throw std::runtime_error(path + ": nenhuma animacao no arquivo");
    const ufbx_anim_stack* stack = s->anim_stacks.data[0];
    const double begin = stack->time_begin, duration = stack->time_end - stack->time_begin;
    if (duration <= 0) throw std::runtime_error(path + ": animacao sem duracao");
    const double fps = s->settings.frames_per_second > 0 ? s->settings.frames_per_second : 30;
    const int frames = std::max(2, int(std::lround(duration * fps)) + 1);
    ozz::animation::offline::RawAnimation raw;
    raw.duration = float(duration);
    const auto names = c.skeleton->joint_names();
    if (!ufbx_find_node(s.get(), names[0])) {  // made for another skeleton: adapt it by bone role
        float travel = 0;
        if (!retarget(s.get(), stack->anim, begin, duration, frames, *c.skeleton, raw, travel))
            throw std::runtime_error(path + ": esqueleto da animacao nao combina com o do modelo (nem por nome, nem como humanoide)");
        auto anim = ozz::animation::offline::AnimationBuilder()(raw);
        if (!anim) throw std::runtime_error(path + ": animacao recusada pelo ozz");
        c.clips[clip] = std::move(anim);
        c.clip_speed[clip] = travel / float(duration);
        return;
    }
    raw.tracks.resize(names.size());
    for (size_t j = 0; j < names.size(); j++) {
        const ufbx_node* n = ufbx_find_node(s.get(), names[j]);
        auto& track = raw.tracks[j];
        const bool root = j == 0;
        float first_x = 0, first_z = 0;  // where the root began (for how far it walked)
        for (int f = 0; f < frames; f++) {
            const double t = std::min(duration, f / fps);
            ozz::math::Transform x;
            if (n) {
                const ufbx_transform local = ufbx_evaluate_transform(stack->anim, n, begin + t);
                x = to_ozz(root ? root_local(n, local) : local);
            } else {  // bone missing in the animation: keep the rest pose
                x = ozz::animation::GetJointRestPoseLocalSpace(*c.skeleton, int(j));
            }
            if (root && f == frames - 1) {  // how far it walked, before taking it out
                const float dx = x.translation.x - first_x, dz = x.translation.z - first_z;
                c.clip_speed[clip] = std::sqrt(dx * dx + dz * dz) / float(duration);
            }
            if (root) {  // in place, over the body (the rest pose's spot; see retarget.cpp)
                const ozz::math::Transform rest = ozz::animation::GetJointRestPoseLocalSpace(*c.skeleton, int(j));
                if (f == 0) first_x = x.translation.x, first_z = x.translation.z;
                x.translation.x = rest.translation.x, x.translation.z = rest.translation.z;
            }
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
    Scene s = open_fbx(path);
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
