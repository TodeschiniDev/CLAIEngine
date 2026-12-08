// asset_info <file.fbx|.glb>: describes a model in a few lines of text (for Claude, who does not see it):
// size in meters, meshes, skin, bones, materials and textures, animations. Units converted to meters, Y up.
#include "ufbx.h"
#include <cstdio>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::printf("uso: asset_info arquivo.fbx [--ossos]\n");
        return 1;
    }
    ufbx_load_opts opts{};
    opts.target_axes = ufbx_axes_right_handed_y_up;
    opts.target_unit_meters = 1.0f;
    ufbx_error error;
    ufbx_scene* s = ufbx_load_file(argv[1], &opts, &error);
    if (!s) {
        std::printf("erro: %s\n", error.description.data);
        return 1;
    }
    const bool bones = argc > 2 && std::string(argv[2]) == "--ossos";
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    size_t vertices = 0, triangles = 0;
    for (size_t i = 0; i < s->meshes.count; i++) {
        const ufbx_mesh* m = s->meshes.data[i];
        vertices += m->num_vertices, triangles += m->num_triangles;
        for (size_t n = 0; n < m->instances.count; n++) {
            const ufbx_node* node = m->instances.data[n];
            for (size_t v = 0; v < m->num_vertices; v++) {
                ufbx_vec3 p = ufbx_transform_position(&node->geometry_to_world, m->vertices.data[v]);
                const float c[3] = {float(p.x), float(p.y), float(p.z)};
                for (int k = 0; k < 3; k++) lo[k] = c[k] < lo[k] ? c[k] : lo[k], hi[k] = c[k] > hi[k] ? c[k] : hi[k];
            }
        }
        std::printf("malha '%s': %zu vertices, %zu triangulos, pele com %zu ossos, %zu materiais, uv %s\n", m->name.data,
                    m->num_vertices, m->num_triangles, m->skin_deformers.count ? m->skin_deformers.data[0]->clusters.count : 0,
                    m->materials.count, m->vertex_uv.exists ? "sim" : "nao");
    }
    if (vertices)
        std::printf("tamanho (m): largura %.2f, altura %.2f, fundo %.2f; base em y=%.2f\n", hi[0] - lo[0], hi[1] - lo[1],
                    hi[2] - lo[2], lo[1]);
    size_t joints = 0;
    for (size_t i = 0; i < s->nodes.count; i++)
        if (s->nodes.data[i]->bone) {
            joints++;
            if (bones) std::printf("  osso %s\n", s->nodes.data[i]->name.data);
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
    }
    ufbx_free_scene(s);
    return 0;
}
