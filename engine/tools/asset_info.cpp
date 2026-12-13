// asset_info <file.fbx|.glb>: describes a model in a few lines of text (for Claude, who does not see it):
// size in meters, meshes, skin, bones, materials and textures, animations. Units converted to meters, Y up.
// --caminho [from s]: only how far ahead the hips go from there, "time, meters, ..." (tools/clip_paths.py).
// --trajeto: where the hips and feet go in each animation (20 samples), to move the body with a clip.
#include "ufbx.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

struct Sample { double t, ahead; };

// The few samples that keep the line within 1 cm of all of them (Douglas-Peucker).
void keep(const std::vector<Sample>& all, size_t a, size_t b, std::vector<Sample>& out) {
    size_t far = a;
    double most = 0.01;
    for (size_t i = a + 1; i < b; i++) {
        const double k = (all[i].t - all[a].t) / (all[b].t - all[a].t);
        const double off = std::fabs(all[i].ahead - (all[a].ahead + (all[b].ahead - all[a].ahead) * k));
        if (off > most) most = off, far = i;
    }
    if (far != a) return keep(all, a, far, out), keep(all, far, b, out);
    out.push_back(all[b]);
}

int hips_path(ufbx_scene* s, double from) {
    const ufbx_node* hips = nullptr;
    for (size_t n = 0; n < s->nodes.count && !hips; n++) {
        std::string name = s->nodes.data[n]->name.data;
        for (char& ch : name) ch = char(ch >= 'A' && ch <= 'Z' ? ch + 32 : ch);
        if (name.find("pelvis") != std::string::npos || name.find("hips") != std::string::npos) hips = s->nodes.data[n];
    }
    if (!hips || !s->anim_stacks.count) return std::printf("erro: sem quadril ou sem animacao\n"), 1;
    const ufbx_anim_stack* a = s->anim_stacks.data[0];
    const double length = a->time_end - a->time_begin - from;
    if (length <= 0) return std::printf("erro: a animacao acaba antes de %.2f s\n", from), 1;
    std::vector<Sample> all, few;
    const int count = int(std::ceil(length * 30));
    for (int k = 0; k <= count; k++) {
        const double t = length * k / count;
        ufbx_scene* at = ufbx_evaluate_scene(s, a->anim, a->time_begin + from + t, nullptr, nullptr);
        const double z = at->nodes.data[hips->typed_id]->node_to_world.cols[3].z;
        all.push_back({t, k ? z - all[0].ahead : z});
        ufbx_free_scene(at);
    }
    all[0].ahead = 0;
    few.push_back(all[0]);
    keep(all, 0, all.size() - 1, few);
    for (size_t i = 0; i < few.size(); i++)
        std::printf("%s%.2f, %.2f", i ? ", " : "", few[i].t, std::fabs(few[i].ahead) < 0.005 ? 0.0 : few[i].ahead);
    std::printf("\n");
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::printf("uso: asset_info arquivo.fbx [--ossos | --trajeto | --caminho [inicio]]\n");
        return 1;
    }
    ufbx_load_opts opts{};
    opts.target_axes = ufbx_axes_right_handed_y_up;
    opts.target_unit_meters = 1.0f;
    opts.space_conversion = UFBX_SPACE_CONVERSION_MODIFY_GEOMETRY;  // same as the engine: meters everywhere
    ufbx_error error;
    ufbx_scene* s = ufbx_load_file(argv[1], &opts, &error);
    if (!s) {
        std::printf("erro: %s\n", error.description.data);
        return 1;
    }
    if (argc > 2 && std::string(argv[2]) == "--caminho") return hips_path(s, argc > 3 ? std::atof(argv[3]) : 0);
    const bool bones = argc > 2 && std::string(argv[2]) == "--ossos";
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    size_t vertices = 0, triangles = 0;
    for (size_t i = 0; i < s->meshes.count; i++) {
        const ufbx_mesh* m = s->meshes.data[i];
        vertices += m->num_vertices, triangles += m->num_triangles;
        float mlo[3] = {1e9f, 1e9f, 1e9f}, mhi[3] = {-1e9f, -1e9f, -1e9f};  // this part alone
        for (size_t n = 0; n < m->instances.count; n++) {
            const ufbx_node* node = m->instances.data[n];
            for (size_t v = 0; v < m->num_vertices; v++) {
                ufbx_vec3 p = ufbx_transform_position(&node->geometry_to_world, m->vertices.data[v]);
                const float c[3] = {float(p.x), float(p.y), float(p.z)};
                for (int k = 0; k < 3; k++) lo[k] = c[k] < lo[k] ? c[k] : lo[k], hi[k] = c[k] > hi[k] ? c[k] : hi[k];
                for (int k = 0; k < 3; k++) mlo[k] = c[k] < mlo[k] ? c[k] : mlo[k], mhi[k] = c[k] > mhi[k] ? c[k] : mhi[k];
            }
        }
        std::printf("malha '%s': %zu vertices, %zu triangulos, pele com %zu ossos, %zu materiais, uv %s\n", m->name.data,
                    m->num_vertices, m->num_triangles, m->skin_deformers.count ? m->skin_deformers.data[0]->clusters.count : 0,
                    m->materials.count, m->vertex_uv.exists ? "sim" : "nao");
        if (bones && m->instances.count)  // where the part sits (x, y, z ranges): e.g. which end of a gun is the barrel
            std::printf("  de (%.2f, %.2f, %.2f) a (%.2f, %.2f, %.2f)\n", mlo[0], mlo[1], mlo[2], mhi[0], mhi[1], mhi[2]);
    }
    if (vertices)
        std::printf("tamanho (m): largura %.2f, altura %.2f, fundo %.2f; base em y=%.2f\n", hi[0] - lo[0], hi[1] - lo[1],
                    hi[2] - lo[2], lo[1]);
    size_t joints = 0;
    for (size_t i = 0; i < s->nodes.count; i++)
        if (s->nodes.data[i]->bone) {
            joints++;
            const ufbx_vec3 w = s->nodes.data[i]->node_to_world.cols[3];  // where it is in the file's own pose
            if (bones) std::printf("  osso %s em (%.2f, %.2f, %.2f)\n", s->nodes.data[i]->name.data, w.x, w.y, w.z);
        }
    std::printf("ossos: %zu\n", joints);
    for (size_t i = 0; i < s->materials.count; i++) {
        const ufbx_material* m = s->materials.data[i];
        const ufbx_texture* t = m->pbr.base_color.texture;
        std::printf("material '%s': cor %s\n", m->name.data, t ? t->relative_filename.data : "(sem textura)");
    }
    for (size_t i = 0; i < s->anim_stacks.count; i++) {
        const ufbx_anim_stack* a = s->anim_stacks.data[i];
        std::printf("animacao '%s': %.2f s (%.0f quadros a %.0f/s)\n", a->name.data, a->time_end - a->time_begin,
                    (a->time_end - a->time_begin) * s->settings.frames_per_second, s->settings.frames_per_second);
        const ufbx_node* hips = nullptr;  // the first bone called pelvis or hips
        for (size_t n = 0; n < s->nodes.count && !hips; n++) {
            std::string name = s->nodes.data[n]->name.data;
            for (char& ch : name) ch = char(ch >= 'A' && ch <= 'Z' ? ch + 32 : ch);
            if (name.find("pelvis") != std::string::npos || name.find("hips") != std::string::npos) hips = s->nodes.data[n];
        }
        if (!(argc > 2 && std::string(argv[2]) == "--trajeto") || !hips) continue;
        const ufbx_node* feet[2] = {nullptr, nullptr};  // foot_l / LeftFoot, foot_r / RightFoot
        for (size_t n = 0; n < s->nodes.count; n++) {
            std::string name = s->nodes.data[n]->name.data;
            for (char& ch : name) ch = char(ch >= 'A' && ch <= 'Z' ? ch + 32 : ch);
            if (name.find("foot") == std::string::npos || name.find("ik") != std::string::npos) continue;
            const bool left = name.find("_l") != std::string::npos || name.find("left") != std::string::npos;
            if (!feet[left ? 0 : 1]) feet[left ? 0 : 1] = s->nodes.data[n];
        }
        std::printf("quadril (%s) x y z; pes (esquerdo, direito) y z; tempo s, metros\n", hips->name.data);
        for (int k = 0; k <= 20; k++) {
            const double t = a->time_begin + (a->time_end - a->time_begin) * k / 20;
            ufbx_scene* at = ufbx_evaluate_scene(s, a->anim, t, nullptr, nullptr);
            const ufbx_vec3 p = at->nodes.data[hips->typed_id]->node_to_world.cols[3];
            std::printf("  %.2f: %.2f %.2f %.2f", t - a->time_begin, p.x, p.y, p.z);
            for (const ufbx_node* f : feet)
                if (f) {
                    const ufbx_vec3 q = at->nodes.data[f->typed_id]->node_to_world.cols[3];
                    std::printf(" | %.2f %.2f", q.y, q.z);
                }
            std::printf("\n");
            ufbx_free_scene(at);
        }
    }
    ufbx_free_scene(s);
    return 0;
}
