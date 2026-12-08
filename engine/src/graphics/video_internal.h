// Partes internas do Video, divididas entre video.cpp (cena 3D) e overlay_gpu.cpp (texto e barras por cima).
// So estes arquivos veem o SDL.
#pragma once
#include "light_gpu.h"
#include "video.h"
#include <SDL3/SDL.h>
#include <stdexcept>
#include <string>
#include <vector>

inline void require(bool ok, const char* desc) {
    if (!ok) throw std::runtime_error(std::string(desc) + ": " + SDL_GetError());
}

struct Uniforms {
    Mat4 mvp, model;
    float color[4];
};

struct GpuMesh {
    SDL_GPUBuffer *vb = nullptr, *ib = nullptr;
    Uint32 index_count = 0;
};

// Texto e barras por cima da cena (overlay_gpu.cpp).
struct OverlayGpu {
    SDL_GPUShader *vs = nullptr, *fs = nullptr;
    SDL_GPUGraphicsPipeline* pipe = nullptr;
    SDL_GPUTextureFormat pipe_format = SDL_GPU_TEXTUREFORMAT_INVALID;
    SDL_GPUTexture* atlas = nullptr;
    SDL_GPUSampler* sampler = nullptr;
    SDL_GPUBuffer* vb = nullptr;
    Uint32 vb_size = 0;
};
void load_overlay_gpu(SDL_GPUDevice* dev, OverlayGpu& t, const std::vector<unsigned char>& vert,
                       const std::vector<unsigned char>& frag, const Font& font);
// Desenha por cima do que ja esta no alvo. Antes do passo de desenho: copia os vertices para a placa.
void draw_overlay(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, OverlayGpu& t, SDL_GPUTexture* target,
                   SDL_GPUTextureFormat format, Uint32 l, Uint32 a, const Overlay& overlay, const Font& font);
void release_overlay_gpu(SDL_GPUDevice* dev, OverlayGpu& t);

struct Video::Impl {
    SDL_GPUDevice* dev = nullptr;
    SDL_Window* window = nullptr;
    SDL_GPUShader *vs = nullptr, *fs = nullptr;
    SDL_GPUGraphicsPipeline* pipe = nullptr;
    SDL_GPUTextureFormat pipe_format = SDL_GPU_TEXTUREFORMAT_INVALID;
    std::vector<GpuMesh> meshes;
    SDL_GPUTexture* depth = nullptr;
    Uint32 depth_w = 0, depth_h = 0;
    OverlayGpu overlay_gpu;
    Font font;

    void pipeline(SDL_GPUTextureFormat format) {
        if (pipe && format == pipe_format) return;
        if (pipe) SDL_ReleaseGPUGraphicsPipeline(dev, pipe);
        SDL_GPUVertexBufferDescription vbd{0, sizeof(Vertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
        SDL_GPUVertexAttribute atr[2] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 0},
                                         {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 12}};
        SDL_GPUColorTargetDescription color{};
        color.format = format;
        SDL_GPUGraphicsPipelineCreateInfo pi{};
        pi.vertex_shader = vs, pi.fragment_shader = fs;
        pi.vertex_input_state = {&vbd, 1, atr, 2};
        pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
        pi.depth_stencil_state.enable_depth_test = true;
        pi.depth_stencil_state.enable_depth_write = true;
        pi.target_info.color_target_descriptions = &color;
        pi.target_info.num_color_targets = 1;
        pi.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
        pi.target_info.has_depth_stencil_target = true;
        pipe = SDL_CreateGPUGraphicsPipeline(dev, &pi);
        require(pipe, "pipeline");
        pipe_format = format;
    }

    void ensure_depth(Uint32 l, Uint32 a) {
        if (depth && l == depth_w && a == depth_h) return;
        if (depth) SDL_ReleaseGPUTexture(dev, depth);
        SDL_GPUTextureCreateInfo ti{};
        ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
        ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        ti.width = l, ti.height = a, ti.layer_count_or_depth = 1, ti.num_levels = 1;
        depth = SDL_CreateGPUTexture(dev, &ti);
        require(depth, "textura de profundidade");
        depth_w = l, depth_h = a;
    }

    void draw(SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* target, SDL_GPUTextureFormat format, Uint32 l, Uint32 a,
                  const View& v, const std::vector<DrawItem>& scene, const Lighting& light, const Overlay& overlay) {
        if (!vs) throw std::runtime_error("faltam os shaders antes de desenhar");
        pipeline(format);
        ensure_depth(l, a);
        float eye[3];
        v.eye(eye);
        Mat4 vp = Mat4::perspective(0.8f, float(l) / float(a), 0.1f, 300.0f) * Mat4::look_at(eye, v.target);
        SDL_GPUColorTargetInfo ct{};
        ct.texture = target, ct.clear_color = {light.sky[0], light.sky[1], light.sky[2], 1};
        ct.load_op = SDL_GPU_LOADOP_CLEAR, ct.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPUDepthStencilTargetInfo pt{};
        pt.texture = depth, pt.clear_depth = 1;
        pt.load_op = SDL_GPU_LOADOP_CLEAR, pt.store_op = SDL_GPU_STOREOP_DONT_CARE;
        SDL_GPURenderPass* rp = SDL_BeginGPURenderPass(cmd, &ct, 1, &pt);
        SDL_BindGPUGraphicsPipeline(rp, pipe);
        LightUniforms ul = prepare_lighting(light, eye);
        SDL_PushGPUFragmentUniformData(cmd, 0, &ul, sizeof ul);
        for (const DrawItem& d : scene) {
            if (d.mesh < 0 || d.mesh >= int(meshes.size())) continue;
            const GpuMesh& mg = meshes[size_t(d.mesh)];
            Uniforms u{vp * d.model, d.model, {d.color[0], d.color[1], d.color[2], d.glow}};
            SDL_GPUBufferBinding bv{mg.vb, 0}, bi{mg.ib, 0};
            SDL_BindGPUVertexBuffers(rp, 0, &bv, 1);
            SDL_BindGPUIndexBuffer(rp, &bi, SDL_GPU_INDEXELEMENTSIZE_32BIT);
            SDL_PushGPUVertexUniformData(cmd, 0, &u, sizeof u);
            SDL_DrawGPUIndexedPrimitives(rp, mg.index_count, 1, 0, 0, 0);
        }
        SDL_EndGPURenderPass(rp);
        if (!overlay.empty() && overlay_gpu.vs) draw_overlay(dev, cmd, overlay_gpu, target, format, l, a, overlay, font);
    }
};

