// Partes internas do Video, divididas entre video.cpp (cena 3D) e tela_gpu.cpp (texto e barras por cima).
// So estes arquivos veem o SDL.
#pragma once
#include "luz_gpu.h"
#include "video.h"
#include <SDL3/SDL.h>
#include <stdexcept>
#include <string>
#include <vector>

inline void exigir(bool ok, const char* o_que) {
    if (!ok) throw std::runtime_error(std::string(o_que) + ": " + SDL_GetError());
}

struct Uniformes {
    Mat4 mvp, modelo;
    float cor[4];
};

struct MalhaGpu {
    SDL_GPUBuffer *vb = nullptr, *ib = nullptr;
    Uint32 n_indices = 0;
};

// Texto e barras por cima da cena (tela_gpu.cpp).
struct TelaGpu {
    SDL_GPUShader *vs = nullptr, *fs = nullptr;
    SDL_GPUGraphicsPipeline* pipe = nullptr;
    SDL_GPUTextureFormat formato_pipe = SDL_GPU_TEXTUREFORMAT_INVALID;
    SDL_GPUTexture* atlas = nullptr;
    SDL_GPUSampler* amostra = nullptr;
    SDL_GPUBuffer* vb = nullptr;
    Uint32 vb_tamanho = 0;
};
void carregar_tela_gpu(SDL_GPUDevice* dev, TelaGpu& t, const std::vector<unsigned char>& vert,
                       const std::vector<unsigned char>& frag, const Fonte& fonte);
// Desenha por cima do que ja esta no alvo. Antes do passo de desenho: copia os vertices para a placa.
void desenhar_tela(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, TelaGpu& t, SDL_GPUTexture* alvo,
                   SDL_GPUTextureFormat formato, Uint32 l, Uint32 a, const Tela& tela, const Fonte& fonte);
void liberar_tela_gpu(SDL_GPUDevice* dev, TelaGpu& t);

struct Video::Dados {
    SDL_GPUDevice* dev = nullptr;
    SDL_Window* janela = nullptr;
    SDL_GPUShader *vs = nullptr, *fs = nullptr;
    SDL_GPUGraphicsPipeline* pipe = nullptr;
    SDL_GPUTextureFormat formato_pipe = SDL_GPU_TEXTUREFORMAT_INVALID;
    std::vector<MalhaGpu> malhas;
    SDL_GPUTexture* prof = nullptr;
    Uint32 prof_l = 0, prof_a = 0;
    TelaGpu tela_gpu;
    Fonte fonte;

    void pipeline(SDL_GPUTextureFormat formato) {
        if (pipe && formato == formato_pipe) return;
        if (pipe) SDL_ReleaseGPUGraphicsPipeline(dev, pipe);
        SDL_GPUVertexBufferDescription vbd{0, sizeof(Vertice), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
        SDL_GPUVertexAttribute atr[2] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 0},
                                         {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 12}};
        SDL_GPUColorTargetDescription cor{};
        cor.format = formato;
        SDL_GPUGraphicsPipelineCreateInfo pi{};
        pi.vertex_shader = vs, pi.fragment_shader = fs;
        pi.vertex_input_state = {&vbd, 1, atr, 2};
        pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
        pi.depth_stencil_state.enable_depth_test = true;
        pi.depth_stencil_state.enable_depth_write = true;
        pi.target_info.color_target_descriptions = &cor;
        pi.target_info.num_color_targets = 1;
        pi.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
        pi.target_info.has_depth_stencil_target = true;
        pipe = SDL_CreateGPUGraphicsPipeline(dev, &pi);
        exigir(pipe, "pipeline");
        formato_pipe = formato;
    }

    void profundidade(Uint32 l, Uint32 a) {
        if (prof && l == prof_l && a == prof_a) return;
        if (prof) SDL_ReleaseGPUTexture(dev, prof);
        SDL_GPUTextureCreateInfo ti{};
        ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
        ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        ti.width = l, ti.height = a, ti.layer_count_or_depth = 1, ti.num_levels = 1;
        prof = SDL_CreateGPUTexture(dev, &ti);
        exigir(prof, "textura de profundidade");
        prof_l = l, prof_a = a;
    }

    void desenhar(SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* alvo, SDL_GPUTextureFormat formato, Uint32 l, Uint32 a,
                  const Vista& v, const std::vector<Desenho>& cena, const Iluminacao& luz, const Tela& tela) {
        if (!vs) throw std::runtime_error("faltam os shaders antes de desenhar");
        pipeline(formato);
        profundidade(l, a);
        float olho[3];
        v.olho(olho);
        Mat4 vp = Mat4::perspectiva(0.8f, float(l) / float(a), 0.1f, 300.0f) * Mat4::olhar_para(olho, v.alvo);
        SDL_GPUColorTargetInfo ct{};
        ct.texture = alvo, ct.clear_color = {luz.ceu[0], luz.ceu[1], luz.ceu[2], 1};
        ct.load_op = SDL_GPU_LOADOP_CLEAR, ct.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPUDepthStencilTargetInfo pt{};
        pt.texture = prof, pt.clear_depth = 1;
        pt.load_op = SDL_GPU_LOADOP_CLEAR, pt.store_op = SDL_GPU_STOREOP_DONT_CARE;
        SDL_GPURenderPass* rp = SDL_BeginGPURenderPass(cmd, &ct, 1, &pt);
        SDL_BindGPUGraphicsPipeline(rp, pipe);
        UniformesLuz ul = preparar_luz(luz, olho);
        SDL_PushGPUFragmentUniformData(cmd, 0, &ul, sizeof ul);
        for (const Desenho& d : cena) {
            if (d.malha < 0 || d.malha >= int(malhas.size())) continue;
            const MalhaGpu& mg = malhas[size_t(d.malha)];
            Uniformes u{vp * d.modelo, d.modelo, {d.cor[0], d.cor[1], d.cor[2], d.brilho}};
            SDL_GPUBufferBinding bv{mg.vb, 0}, bi{mg.ib, 0};
            SDL_BindGPUVertexBuffers(rp, 0, &bv, 1);
            SDL_BindGPUIndexBuffer(rp, &bi, SDL_GPU_INDEXELEMENTSIZE_32BIT);
            SDL_PushGPUVertexUniformData(cmd, 0, &u, sizeof u);
            SDL_DrawGPUIndexedPrimitives(rp, mg.n_indices, 1, 0, 0, 0);
        }
        SDL_EndGPURenderPass(rp);
        if (!tela.vazia() && tela_gpu.vs) desenhar_tela(dev, cmd, tela_gpu, alvo, formato, l, a, tela, fonte);
    }
};

