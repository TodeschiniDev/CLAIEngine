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

struct GpuMesh {
    SDL_GPUBuffer *vb = nullptr, *ib = nullptr;
    Uint32 index_count = 0;
    float radius = 0;  // bounding sphere around the mesh origin (for culling)
};

// Scene in batches (scene_gpu.cpp): one draw call per mesh, objects outside the view skipped.
struct SceneGpu {
    SDL_GPUBuffer* instances = nullptr;
    Uint32 capacity = 0;
};
struct SceneBatch {
    std::vector<std::pair<int, Uint32>> groups;  // mesh, instance count (in buffer order)
    Uint32 drawn = 0, culled = 0;
};
SceneBatch prepare_scene(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, SceneGpu& g, const std::vector<GpuMesh>& meshes,
                         const Mat4& vp, const std::vector<DrawItem>& scene);
void draw_scene(SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, const SceneGpu& g, const std::vector<GpuMesh>& meshes,
                const SceneBatch& b, const Mat4& vp);
void release_scene_gpu(SDL_GPUDevice* dev, SceneGpu& g);
Uint32 instance_stride();

// Animated characters (skinned_gpu.cpp): bones of all characters of the frame in one storage buffer.
struct SkinnedGpu {
    SDL_GPUShader *vs = nullptr, *fs = nullptr;
    SDL_GPUGraphicsPipeline* pipe = nullptr;
    SDL_GPUTextureFormat pipe_format = SDL_GPU_TEXTUREFORMAT_INVALID;
    std::vector<GpuMesh> meshes;
    std::vector<SDL_GPUTexture*> textures;
    SDL_GPUTexture* white = nullptr;
    SDL_GPUSampler* sampler = nullptr;
    SDL_GPUBuffer* bones = nullptr;
    Uint32 capacity = 0;
};
void load_skinned_gpu(SDL_GPUDevice* dev, SkinnedGpu& g, const std::vector<unsigned char>& vert,
                      const std::vector<unsigned char>& frag);
int upload_skinned_mesh(SDL_GPUDevice* dev, SkinnedGpu& g, const std::vector<SkinnedVertex>& vertices,
                        const std::vector<uint32_t>& indices);
int upload_texture_gpu(SDL_GPUDevice* dev, SkinnedGpu& g, const Image& img);
// Before the render pass: copies the bones to the card. Returns how many characters will be drawn.
Uint32 prepare_skinned(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, SkinnedGpu& g, const std::vector<SkinnedItem>& items);
// Inside the scene's render pass (same depth). 'light' is pushed again for this pipeline.
void draw_skinned(SDL_GPUDevice* dev, SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, SkinnedGpu& g,
                  const std::vector<SkinnedItem>& items, const Mat4& vp, const LightUniforms& light,
                  SDL_GPUTextureFormat format, SDL_GPUTextureFormat depth_format);
void release_skinned_gpu(SDL_GPUDevice* dev, SkinnedGpu& g);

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
    SceneGpu scene_gpu;
    SkinnedGpu skinned_gpu;
    FrameStats stats;
    Font font;
    FrameLayer* layer = nullptr;

    void pipeline(SDL_GPUTextureFormat format) {
        if (pipe && format == pipe_format) return;
        if (pipe) SDL_ReleaseGPUGraphicsPipeline(dev, pipe);
        SDL_GPUVertexBufferDescription vbd[2] = {{0, sizeof(Vertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0},
                                                 {1, instance_stride(), SDL_GPU_VERTEXINPUTRATE_INSTANCE, 0}};
        const auto f3 = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, f4 = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
        SDL_GPUVertexAttribute atr[8] = {{0, 0, f3, 0},  {1, 0, f3, 12}, {2, 1, f4, 0},  {3, 1, f4, 16},
                                         {4, 1, f4, 32}, {5, 1, f4, 48}, {6, 1, f4, 64},  // model columns, color
                                         {7, 0, f3, 24}};                                  // vertex color
        SDL_GPUColorTargetDescription color{};
        color.format = format;
        SDL_GPUGraphicsPipelineCreateInfo pi{};
        pi.vertex_shader = vs, pi.fragment_shader = fs;
        pi.vertex_input_state = {vbd, 2, atr, 8};
        pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
        pi.depth_stencil_state.enable_depth_test = true;
        pi.depth_stencil_state.enable_depth_write = true;
        pi.target_info.color_target_descriptions = &color;
        pi.target_info.num_color_targets = 1;
        pi.target_info.depth_stencil_format = depth_format();
        pi.target_info.has_depth_stencil_target = true;
        pipe = SDL_CreateGPUGraphicsPipeline(dev, &pi);
        require(pipe, "pipeline");
        pipe_format = format;
    }

    // Depth with 32 bits (16 made far surfaces flicker); falls back if the card lacks it.
    SDL_GPUTextureFormat depth_format() const {
        for (auto f : {SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTUREFORMAT_D24_UNORM})
            if (SDL_GPUTextureSupportsFormat(dev, f, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET)) return f;
        return SDL_GPU_TEXTUREFORMAT_D16_UNORM;
    }

    void ensure_depth(Uint32 l, Uint32 a) {
        if (depth && l == depth_w && a == depth_h) return;
        if (depth) SDL_ReleaseGPUTexture(dev, depth);
        SDL_GPUTextureCreateInfo ti{};
        ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = depth_format();
        ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        ti.width = l, ti.height = a, ti.layer_count_or_depth = 1, ti.num_levels = 1;
        depth = SDL_CreateGPUTexture(dev, &ti);
        require(depth, "textura de profundidade");
        depth_w = l, depth_h = a;
    }

    void draw(SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* target, SDL_GPUTextureFormat format, Uint32 l, Uint32 a,
                  const View& v, const std::vector<DrawItem>& scene, const Lighting& light, const Overlay& overlay,
                  const std::vector<SkinnedItem>& skinned) {
        if (!vs) throw std::runtime_error("faltam os shaders antes de desenhar");
        pipeline(format);
        ensure_depth(l, a);
        float eye[3];
        v.eye(eye);
        Mat4 vp = Mat4::perspective(FIELD_OF_VIEW, float(l) / float(a), 0.25f, 300.0f) * Mat4::look_at(eye, v.target);
        SceneBatch batch = prepare_scene(dev, cmd, scene_gpu, meshes, vp, scene);  // before the render pass
        const Uint32 characters = skinned_gpu.vs ? prepare_skinned(dev, cmd, skinned_gpu, skinned) : 0;
        stats.drawn = batch.drawn + characters, stats.culled = batch.culled;
        stats.batches = Uint32(batch.groups.size()) + characters;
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
        draw_scene(rp, cmd, scene_gpu, meshes, batch, vp);
        if (characters) draw_skinned(dev, rp, cmd, skinned_gpu, skinned, vp, ul, format, depth_format());
        SDL_EndGPURenderPass(rp);
        if (!overlay.empty() && overlay_gpu.vs) draw_overlay(dev, cmd, overlay_gpu, target, format, l, a, overlay, font);
    }
};

