#include "modelo.h"
#include <memory>
#include <stdexcept>

#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

namespace {

using Gltf = std::unique_ptr<cgltf_data, decltype(&cgltf_free)>;

void ler3(const cgltf_accessor* a, cgltf_size i, float* saida) {
    float v[4] = {1, 1, 1, 1};
    cgltf_accessor_read_float(a, i, v, 4);
    saida[0] = v[0], saida[1] = v[1], saida[2] = v[2];
}

void primitiva(const cgltf_primitive& p, const float mundo[16], const std::string& nome, Malha& m) {
    if (p.type != cgltf_primitive_type_triangles)
        throw std::runtime_error(nome + ": so triangulos sao aceitos (exporte com 'triangular')");
    const cgltf_accessor *pos = nullptr, *nor = nullptr, *cor = nullptr;
    for (cgltf_size i = 0; i < p.attributes_count; i++) {
        const cgltf_attribute& a = p.attributes[i];
        if (a.type == cgltf_attribute_type_position) pos = a.data;
        if (a.type == cgltf_attribute_type_normal) nor = a.data;
        if (a.type == cgltf_attribute_type_color && a.index == 0) cor = a.data;
    }
    if (!pos) throw std::runtime_error(nome + ": malha sem POSITION");
    if (!nor) throw std::runtime_error(nome + ": malha sem NORMAL (exporte com normais)");
    float base[3] = {1, 1, 1};
    if (p.material && p.material->has_pbr_metallic_roughness)
        for (int k = 0; k < 3; k++) base[k] = p.material->pbr_metallic_roughness.base_color_factor[k];

    uint32_t inicio = uint32_t(m.vertices.size());
    for (cgltf_size i = 0; i < pos->count; i++) {
        Vertice v;
        float l[3], n[3];
        ler3(pos, i, l);
        ler3(nor, i, n);
        for (int r = 0; r < 3; r++) {  // matriz do glTF: coluna por coluna
            v.pos[r] = mundo[r] * l[0] + mundo[4 + r] * l[1] + mundo[8 + r] * l[2] + mundo[12 + r];
            v.normal[r] = mundo[r] * n[0] + mundo[4 + r] * n[1] + mundo[8 + r] * n[2];
        }
        if (cor) ler3(cor, i, v.cor);
        else v.cor[0] = base[0], v.cor[1] = base[1], v.cor[2] = base[2];
        m.vertices.push_back(v);
    }
    if (p.indices)
        for (cgltf_size i = 0; i < p.indices->count; i++)
            m.indices.push_back(inicio + uint32_t(cgltf_accessor_read_index(p.indices, i)));
    else
        for (cgltf_size i = 0; i < pos->count; i++) m.indices.push_back(inicio + uint32_t(i));
}

}  // namespace

Malha carregar_gltf(const std::string& caminho) {
    cgltf_options opcoes{};
    cgltf_data* bruto = nullptr;
    cgltf_result r = cgltf_parse_file(&opcoes, caminho.c_str(), &bruto);
    Gltf dados(bruto, &cgltf_free);
    if (r == cgltf_result_file_not_found) throw std::runtime_error("arquivo nao encontrado: " + caminho);
    if (r != cgltf_result_success) throw std::runtime_error(caminho + " nao e um glTF valido (erro " + std::to_string(r) + ")");
    if (cgltf_load_buffers(&opcoes, bruto, caminho.c_str()) != cgltf_result_success)
        throw std::runtime_error(caminho + ": dados da malha (buffers) nao encontrados");

    Malha m;
    for (cgltf_size i = 0; i < bruto->nodes_count; i++) {
        const cgltf_node& no = bruto->nodes[i];
        if (!no.mesh) continue;
        float mundo[16];
        cgltf_node_transform_world(&no, mundo);
        std::string nome = no.name ? no.name : "no " + std::to_string(i);
        for (cgltf_size k = 0; k < no.mesh->primitives_count; k++) primitiva(no.mesh->primitives[k], mundo, nome, m);
    }
    if (m.indices.empty()) throw std::runtime_error(caminho + ": nenhuma malha na cena");
    return m;
}
