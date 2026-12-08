// Animated characters on the GPU: each vertex follows up to 4 bones (skinned.vert), colored by a texture
// (skinned.frag) and lit like the scene. The bones of every character of the frame go in one storage buffer.
#include "video_internal.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace {

static_assert(sizeof(SkinnedVertex) == 56, "skinned.vert reads this layout");

// Vertex uniforms of skinned.vert (std140).
struct CharacterUniforms {
    float vp[16], model[16];
    Uint32 first_bone[4];
    float tint[4];
};

void upload_buffer(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, SDL_GPUBuffer* to, const void* data, Uint32 bytes) {
    SDL_GPUTransferBufferCreateInfo ti{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, bytes, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev, &ti);
    std::memcpy(SDL_MapGPUTransferBuffer(dev, tb, false), data, bytes);
    SDL_UnmapGPUTransferBuffer(dev, tb);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation from{tb, 0};
    SDL_GPUBufferRegion region{to, 0, bytes};
    SDL_UploadToGPUBuffer(cp, &from, &region, false);
    SDL_EndGPUCopyPass(cp);
    SDL_ReleaseGPUTransferBuffer(dev, tb);  // SDL frees it after the GPU uses it
}

SDL_GPUTexture* make_texture(SDL_GPUDevice* dev, const Image& img) {
    const Uint32 w = Uint32(img.width), h = Uint32(img.height);
    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ti.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;  // color target: for the mipmaps
    ti.width = w, ti.height = h, ti.layer_count_or_depth = 1;
    ti.num_levels = Uint32(std::floor(std::log2(float(std::max(w, h))))) + 1;
    SDL_GPUTexture* tex = SDL_CreateGPUTexture(dev, &ti);
    require(tex, "textura");
    const Uint32 bytes = w * h * 4;
    SDL_GPUTransferBufferCreateInfo bi{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, bytes, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev, &bi);
    std::memcpy(SDL_MapGPUTransferBuffer(dev, tb, false), img.rgba.data(), bytes);
    SDL_UnmapGPUTransferBuffer(dev, tb);
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureTransferInfo from{};
    from.transfer_buffer = tb;
    SDL_GPUTextureRegion to{};
    to.texture = tex, to.w = w, to.h = h, to.d = 1;
    SDL_UploadToGPUTexture(cp, &from, &to, false);
    SDL_EndGPUCopyPass(cp);
    if (ti.num_levels > 1) SDL_GenerateMipmapsForGPUTexture(cmd, tex);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(dev, tb);
    return tex;
}

void pipeline(SDL_GPUDevice* dev, SkinnedGpu& g, SDL_GPUTextureFormat format, SDL_GPUTextureFormat depth_format) {
    if (g.pipe && format == g.pipe_format) return;
    if (g.pipe) SDL_ReleaseGPUGraphicsPipeline(dev, g.pipe);
    SDL_GPUVertexBufferDescription vbd{0, sizeof(SkinnedVertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
    SDL_GPUVertexAttribute atr[5] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 0},
                                     {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 12},
                                     {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, 24},
                                     {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_USHORT4, 32},
                                     {4, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 40}};
    SDL_GPUColorTargetDescription color{};
    color.format = format;
    SDL_GPUGraphicsPipelineCreateInfo pi{};
    pi.vertex_shader = g.vs, pi.fragment_shader = g.fs;
    pi.vertex_input_state = {&vbd, 1, atr, 5};
    pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
    pi.depth_stencil_state.enable_depth_test = true;
    pi.depth_stencil_state.enable_depth_write = true;
    pi.target_info.color_target_descriptions = &color;
    pi.target_info.num_color_targets = 1;
    pi.target_info.depth_stencil_format = depth_format;
    pi.target_info.has_depth_stencil_target = true;
    g.pipe = SDL_CreateGPUGraphicsPipeline(dev, &pi);
    require(g.pipe, "pipeline dos personagens");
    g.pipe_format = format;
}

}  // namespace

void load_skinned_gpu(SDL_GPUDevice* dev, SkinnedGpu& g, const std::vector<unsigned char>& vert,
                      const std::vector<unsigned char>& frag) {
    SDL_WaitForGPUIdle(dev);
    if (g.pipe) SDL_ReleaseGPUGraphicsPipeline(dev, g.pipe), g.pipe = nullptr;
    for (SDL_GPUShader* s : {g.vs, g.fs})
        if (s) SDL_ReleaseGPUShader(dev, s);
    SDL_GPUShaderCreateInfo si{};
    si.entrypoint = "main", si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    si.code = vert.data(), si.code_size = vert.size(), si.stage = SDL_GPU_SHADERSTAGE_VERTEX;
    si.num_uniform_buffers = 1, si.num_storage_buffers = 1;
    g.vs = SDL_CreateGPUShader(dev, &si);
    si = SDL_GPUShaderCreateInfo{};
    si.entrypoint = "main", si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    si.code = frag.data(), si.code_size = frag.size(), si.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    si.num_uniform_buffers = 1, si.num_samplers = 1;
    g.fs = SDL_CreateGPUShader(dev, &si);
    require(g.vs && g.fs, "shaders dos personagens");
    if (!g.sampler) {
        SDL_GPUSamplerCreateInfo ai{};
        ai.min_filter = ai.mag_filter = SDL_GPU_FILTER_LINEAR, ai.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
        ai.address_mode_u = ai.address_mode_v = ai.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
        ai.max_lod = 1000;
        g.sampler = SDL_CreateGPUSampler(dev, &ai);
        Image white;
        white.width = white.height = 1, white.rgba = {255, 255, 255, 255};
        g.white = make_texture(dev, white);
        require(g.sampler, "amostrador");
    }
}

int upload_skinned_mesh(SDL_GPUDevice* dev, SkinnedGpu& g, const std::vector<SkinnedVertex>& vertices,
                        const std::vector<uint32_t>& indices) {
    GpuMesh mg;
    const Uint32 tv = Uint32(vertices.size() * sizeof(SkinnedVertex)), tidx = Uint32(indices.size() * 4);
    SDL_GPUBufferCreateInfo bi{SDL_GPU_BUFFERUSAGE_VERTEX, tv, 0};
    mg.vb = SDL_CreateGPUBuffer(dev, &bi);
    bi.usage = SDL_GPU_BUFFERUSAGE_INDEX, bi.size = tidx;
    mg.ib = SDL_CreateGPUBuffer(dev, &bi);
    require(mg.vb && mg.ib, "memoria do personagem");
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev);
    upload_buffer(dev, cmd, mg.vb, vertices.data(), tv);
    upload_buffer(dev, cmd, mg.ib, indices.data(), tidx);
    SDL_SubmitGPUCommandBuffer(cmd);
    mg.index_count = Uint32(indices.size());
    g.meshes.push_back(mg);
    return int(g.meshes.size() - 1);
}

int upload_texture_gpu(SDL_GPUDevice* dev, SkinnedGpu& g, const Image& img) {
    if (img.width <= 0 || img.height <= 0) return -1;
    g.textures.push_back(make_texture(dev, img));
    return int(g.textures.size() - 1);
}

Uint32 prepare_skinned(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, SkinnedGpu& g, const std::vector<SkinnedItem>& items) {
    std::vector<float> all;
    Uint32 count = 0;
    for (const SkinnedItem& it : items) {
        if (it.mesh < 0 || it.mesh >= int(g.meshes.size()) || it.bones.empty()) continue;
        for (const auto& b : it.bones) all.insert(all.end(), b.begin(), b.end());
        count++;
    }
    if (!count) return 0;
    const Uint32 bytes = Uint32(all.size() * sizeof(float));
    if (bytes > g.capacity) {
        if (g.bones) SDL_ReleaseGPUBuffer(dev, g.bones);
        g.capacity = std::max(bytes, g.capacity * 2);
        SDL_GPUBufferCreateInfo bi{SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ, g.capacity, 0};
        g.bones = SDL_CreateGPUBuffer(dev, &bi);
        require(g.bones, "memoria dos ossos");
    }
    upload_buffer(dev, cmd, g.bones, all.data(), bytes);
    return count;
}

void draw_skinned(SDL_GPUDevice* dev, SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, SkinnedGpu& g,
                  const std::vector<SkinnedItem>& items, const Mat4& vp, const LightUniforms& light,
                  SDL_GPUTextureFormat format, SDL_GPUTextureFormat depth_format) {
    pipeline(dev, g, format, depth_format);
    SDL_BindGPUGraphicsPipeline(rp, g.pipe);
    SDL_PushGPUFragmentUniformData(cmd, 0, &light, sizeof light);
    SDL_BindGPUVertexStorageBuffers(rp, 0, &g.bones, 1);
    Uint32 first = 0;
    for (const SkinnedItem& it : items) {
        if (it.mesh < 0 || it.mesh >= int(g.meshes.size()) || it.bones.empty()) continue;
        const GpuMesh& mg = g.meshes[size_t(it.mesh)];
        CharacterUniforms u{};
        std::memcpy(u.vp, vp.m, sizeof u.vp);
        std::memcpy(u.model, it.model.m, sizeof u.model);
        u.first_bone[0] = first;
        u.tint[0] = it.tint[0], u.tint[1] = it.tint[1], u.tint[2] = it.tint[2];
        SDL_PushGPUVertexUniformData(cmd, 0, &u, sizeof u);
        const bool textured = it.texture >= 0 && it.texture < int(g.textures.size());
        SDL_GPUTextureSamplerBinding ts{textured ? g.textures[size_t(it.texture)] : g.white, g.sampler};
        SDL_BindGPUFragmentSamplers(rp, 0, &ts, 1);
        SDL_GPUBufferBinding bv{mg.vb, 0}, bi{mg.ib, 0};
        SDL_BindGPUVertexBuffers(rp, 0, &bv, 1);
        SDL_BindGPUIndexBuffer(rp, &bi, SDL_GPU_INDEXELEMENTSIZE_32BIT);
        SDL_DrawGPUIndexedPrimitives(rp, mg.index_count, 1, 0, 0, 0);
        first += Uint32(it.bones.size());
    }
}

void release_skinned_gpu(SDL_GPUDevice* dev, SkinnedGpu& g) {
    for (GpuMesh& m : g.meshes)
        if (m.vb) SDL_ReleaseGPUBuffer(dev, m.vb), SDL_ReleaseGPUBuffer(dev, m.ib);
    for (SDL_GPUTexture* t : g.textures) SDL_ReleaseGPUTexture(dev, t);
    if (g.white) SDL_ReleaseGPUTexture(dev, g.white);
    if (g.sampler) SDL_ReleaseGPUSampler(dev, g.sampler);
    if (g.bones) SDL_ReleaseGPUBuffer(dev, g.bones);
    if (g.pipe) SDL_ReleaseGPUGraphicsPipeline(dev, g.pipe);
    for (SDL_GPUShader* s : {g.vs, g.fs})
        if (s) SDL_ReleaseGPUShader(dev, s);
    g = SkinnedGpu{};
}
