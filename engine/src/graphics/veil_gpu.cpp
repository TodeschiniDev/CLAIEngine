// See-through shapes in the world (Overlay::veil): after the scene, in its render pass, behind walls hidden by its
// depth but not writing it (they never hide each other or what is drawn after).
#include "video_internal.h"
#include <cstring>

void load_veil_gpu(SDL_GPUDevice* dev, VeilGpu& t, const std::vector<unsigned char>& vert, const std::vector<unsigned char>& frag) {
    release_veil_gpu(dev, t);
    SDL_GPUShaderCreateInfo si{};
    si.entrypoint = "main", si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    si.code = vert.data(), si.code_size = vert.size(), si.stage = SDL_GPU_SHADERSTAGE_VERTEX, si.num_uniform_buffers = 1;
    t.vs = SDL_CreateGPUShader(dev, &si);
    si.code = frag.data(), si.code_size = frag.size(), si.stage = SDL_GPU_SHADERSTAGE_FRAGMENT, si.num_uniform_buffers = 0;
    t.fs = SDL_CreateGPUShader(dev, &si);
    require(t.vs && t.fs, "shaders do translucido");
}

namespace {

void pipeline(SDL_GPUDevice* dev, VeilGpu& t, SDL_GPUTextureFormat format, SDL_GPUTextureFormat depth) {
    if (t.pipe && format == t.pipe_format) return;
    if (t.pipe) SDL_ReleaseGPUGraphicsPipeline(dev, t.pipe);
    SDL_GPUVertexBufferDescription vbd{0, sizeof(VeilVertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
    SDL_GPUVertexAttribute atr[2] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 0}, {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 12}};
    SDL_GPUColorTargetDescription color{};
    color.format = format;
    SDL_GPUColorTargetBlendState& m = color.blend_state;
    m.enable_blend = true;
    m.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA, m.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    m.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE, m.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    m.color_blend_op = m.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    SDL_GPUGraphicsPipelineCreateInfo pi{};
    pi.vertex_shader = t.vs, pi.fragment_shader = t.fs;
    pi.vertex_input_state = {&vbd, 1, atr, 2};
    pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    pi.depth_stencil_state.enable_depth_test = true;
    pi.depth_stencil_state.enable_depth_write = false;
    // Toward the eye a little: lying exactly on a floor it wins everywhere instead of flickering in stripes.
    pi.rasterizer_state.enable_depth_bias = true, pi.rasterizer_state.depth_bias_constant_factor = -16, pi.rasterizer_state.depth_bias_slope_factor = -2;
    pi.target_info.color_target_descriptions = &color;
    pi.target_info.num_color_targets = 1;
    pi.target_info.has_depth_stencil_target = true;
    pi.target_info.depth_stencil_format = depth;
    t.pipe = SDL_CreateGPUGraphicsPipeline(dev, &pi);
    require(t.pipe, "pipeline do translucido");
    t.pipe_format = format;
}

}  // namespace

Uint32 prepare_veil(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, VeilGpu& t, const std::vector<VeilVertex>& v) {
    if (v.empty() || !t.vs) return 0;
    const Uint32 len = Uint32(v.size() * sizeof(VeilVertex));
    if (len > t.vb_size) {
        if (t.vb) SDL_ReleaseGPUBuffer(dev, t.vb);
        SDL_GPUBufferCreateInfo bi{SDL_GPU_BUFFERUSAGE_VERTEX, len, 0};
        t.vb = SDL_CreateGPUBuffer(dev, &bi);
        require(t.vb, "memoria do translucido");
        t.vb_size = len;
    }
    SDL_GPUTransferBufferCreateInfo ti{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, len, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev, &ti);
    std::memcpy(SDL_MapGPUTransferBuffer(dev, tb, false), v.data(), len);
    SDL_UnmapGPUTransferBuffer(dev, tb);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation from{tb, 0};
    SDL_GPUBufferRegion to{t.vb, 0, len};
    SDL_UploadToGPUBuffer(cp, &from, &to, true);
    SDL_EndGPUCopyPass(cp);
    SDL_ReleaseGPUTransferBuffer(dev, tb);
    return Uint32(v.size());
}

void draw_veil(SDL_GPUDevice* dev, SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, VeilGpu& t, Uint32 count,
               const Mat4& vp, SDL_GPUTextureFormat format, SDL_GPUTextureFormat depth) {
    if (!count) return;
    pipeline(dev, t, format, depth);
    SDL_BindGPUGraphicsPipeline(rp, t.pipe);
    SDL_PushGPUVertexUniformData(cmd, 0, vp.m, sizeof vp.m);
    SDL_GPUBufferBinding bv{t.vb, 0};
    SDL_BindGPUVertexBuffers(rp, 0, &bv, 1);
    SDL_DrawGPUPrimitives(rp, count, 1, 0, 0);
}

void release_veil_gpu(SDL_GPUDevice* dev, VeilGpu& t) {
    if (t.pipe) SDL_ReleaseGPUGraphicsPipeline(dev, t.pipe);
    if (t.vb) SDL_ReleaseGPUBuffer(dev, t.vb);
    for (SDL_GPUShader* s : {t.vs, t.fs})
        if (s) SDL_ReleaseGPUShader(dev, s);
    t = VeilGpu{};
}
