// Scene drawing in batches: one draw call per mesh with all of its objects at once (instancing).
// Objects outside the camera view are skipped (frustum culling) before anything goes to the GPU.
#include "video_internal.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace {

struct Instance {
    float model[16];
    float color[4];  // a = glow, +100 when cut, +1000 with grain; -1 = with height lines
};

// Planes of the camera view (left, right, bottom, top, far) from the view-projection matrix (columns).
// Near is left out on purpose: it only cuts objects behind the camera eye, which the side planes already do.
void view_planes(const Mat4& vp, float planes[5][4]) {
    auto row = [&](int i, float r[4]) {
        for (int k = 0; k < 4; k++) r[k] = vp.m[k * 4 + i];
    };
    float r0[4], r1[4], r2[4], r3[4];
    row(0, r0), row(1, r1), row(2, r2), row(3, r3);
    for (int k = 0; k < 4; k++) {
        planes[0][k] = r3[k] + r0[k], planes[1][k] = r3[k] - r0[k];
        planes[2][k] = r3[k] + r1[k], planes[3][k] = r3[k] - r1[k];
        planes[4][k] = r3[k] - r2[k];
    }
    for (int i = 0; i < 5; i++) {
        float* p = planes[i];
        float n = std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
        for (int k = 0; k < 4; k++) p[k] /= n;
    }
}

bool visible(const float planes[5][4], const float c[3], float radius) {
    for (int i = 0; i < 5; i++)
        if (planes[i][0] * c[0] + planes[i][1] * c[1] + planes[i][2] * c[2] + planes[i][3] < -radius) return false;
    return true;
}

}  // namespace

SceneBatch prepare_scene(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, SceneGpu& g, const std::vector<GpuMesh>& meshes,
                         const Mat4& vp, const std::vector<DrawItem>& scene, Which which) {
    SceneBatch b;
    float planes[5][4];
    view_planes(vp, planes);
    std::vector<size_t> keep;
    keep.reserve(scene.size());
    for (size_t i = 0; i < scene.size(); i++) {
        const DrawItem& d = scene[i];
        if (d.glass != (which == Which::glass)) continue;  // panes only in their own pass
        if ((which == Which::solid || which == Which::ghost) && d.ghost != (which == Which::ghost)) continue;
        if (d.mesh < 0 || d.mesh >= int(meshes.size()) || !meshes[size_t(d.mesh)].vb) continue;
        const float* m = d.model.m;
        const float center[3] = {m[12], m[13], m[14]};
        if (visible(planes, center, meshes[size_t(d.mesh)].radius * d.model.longest())) keep.push_back(i);
        else b.culled++;
    }
    std::stable_sort(keep.begin(), keep.end(), [&](size_t a, size_t c) { return scene[a].mesh < scene[c].mesh; });
    b.drawn = Uint32(keep.size());
    if (keep.empty()) return b;

    const Uint32 bytes = Uint32(keep.size() * sizeof(Instance));
    if (bytes > g.capacity) {
        if (g.instances) SDL_ReleaseGPUBuffer(dev, g.instances);
        g.capacity = std::max(bytes, g.capacity * 2);
        SDL_GPUBufferCreateInfo bi{SDL_GPU_BUFFERUSAGE_VERTEX, g.capacity, 0};
        g.instances = SDL_CreateGPUBuffer(dev, &bi);
        require(g.instances, "memoria das instancias");
    }
    SDL_GPUTransferBufferCreateInfo ti{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, bytes, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev, &ti);
    auto* out = static_cast<Instance*>(SDL_MapGPUTransferBuffer(dev, tb, false));
    for (size_t k = 0; k < keep.size(); k++) {
        const DrawItem& d = scene[keep[k]];
        std::memcpy(out[k].model, d.model.m, sizeof out[k].model);
        out[k].color[0] = d.color[0], out[k].color[1] = d.color[1], out[k].color[2] = d.color[2], out[k].color[3] = d.contours ? -1.0f : d.glow + (d.cut ? 100.0f : 0.0f) + (d.grain ? 1000.0f : 0.0f) + (d.glass ? 10000.0f : 0.0f);
        if (b.groups.empty() || b.groups.back().first != d.mesh) b.groups.push_back({d.mesh, 0});
        b.groups.back().second++;
    }
    SDL_UnmapGPUTransferBuffer(dev, tb);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation from{tb, 0};
    SDL_GPUBufferRegion to{g.instances, 0, bytes};
    SDL_UploadToGPUBuffer(cp, &from, &to, true);
    SDL_EndGPUCopyPass(cp);
    SDL_ReleaseGPUTransferBuffer(dev, tb);  // SDL frees it after the GPU uses it
    return b;
}

void draw_scene(SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, const SceneGpu& g, const std::vector<GpuMesh>& meshes,
                const SceneBatch& b, const Mat4& vp, const SkinnedGpu* textures, const SDL_GPUTextureSamplerBinding* shadow) {
    SDL_PushGPUVertexUniformData(cmd, 0, vp.m, sizeof vp.m);
    Uint32 first = 0;
    for (const auto& [mesh, count] : b.groups) {
        const GpuMesh& mg = meshes[size_t(mesh)];
        SDL_GPUBufferBinding bv[2] = {{mg.vb, 0}, {g.instances, Uint32(first * sizeof(Instance))}};
        SDL_GPUBufferBinding bi{mg.ib, 0};
        SDL_BindGPUVertexBuffers(rp, 0, bv, 2);
        SDL_BindGPUIndexBuffer(rp, &bi, SDL_GPU_INDEXELEMENTSIZE_32BIT);
        if (textures) {
            const int count_t = int(textures->textures.size());
            auto has = [&](int t) { return t >= 0 && t < count_t; };
            auto pick = [&](int t) { return SDL_GPUTextureSamplerBinding{has(t) ? textures->textures[size_t(t)] : textures->white, textures->sampler}; };
            SDL_GPUTextureSamplerBinding ts[4] = {pick(mg.texture), *shadow, pick(mg.normal_map), pick(mg.rough_map)};
            SDL_BindGPUFragmentSamplers(rp, 0, ts, 4);
            const float material[4] = {has(mg.normal_map) ? 1.0f : 0.0f, has(mg.rough_map) ? 1.0f : 0.0f, mg.tile[0], mg.tile[1]};
            SDL_PushGPUFragmentUniformData(cmd, 1, material, sizeof material);
        }
        SDL_DrawGPUIndexedPrimitives(rp, mg.index_count, count, 0, 0, 0);
        first += count;
    }
}

SDL_GPUGraphicsPipeline* scene_pipeline(SDL_GPUDevice* dev, SDL_GPUShader* vs, SDL_GPUShader* fs, SDL_GPUTextureFormat color,
                                        SDL_GPUTextureFormat depth, Pass pass) {
    SDL_GPUVertexBufferDescription vbd[2] = {{0, sizeof(Vertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0},
                                             {1, instance_stride(), SDL_GPU_VERTEXINPUTRATE_INSTANCE, 0}};
    const auto f3 = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, f4 = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
    SDL_GPUVertexAttribute atr[9] = {{0, 0, f3, 0},  {1, 0, f3, 12}, {2, 1, f4, 0},  {3, 1, f4, 16},
                                     {4, 1, f4, 32}, {5, 1, f4, 48}, {6, 1, f4, 64},  // model columns, color
                                     {7, 0, f3, 24},                                   // vertex color
                                     {8, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, 36}};  // texture place
    SDL_GPUColorTargetDescription target{};
    target.format = color;
    SDL_GPUGraphicsPipelineCreateInfo pi{};
    pi.vertex_shader = vs, pi.fragment_shader = fs;
    pi.vertex_input_state = {vbd, 2, atr, 9};
    pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
    pi.depth_stencil_state.enable_depth_test = true;
    pi.depth_stencil_state.enable_depth_write = true;
    as_ghost(pi, target, pass);
    const bool shadow = color == SDL_GPU_TEXTUREFORMAT_INVALID;
    if (shadow) {  // pushed back a little more where the surface slants: no shadow of a surface on itself
        pi.rasterizer_state.enable_depth_bias = true, pi.rasterizer_state.enable_depth_clip = true;  // clip: what is nearer than the lamp's skip is left out, not flattened
        pi.rasterizer_state.depth_bias_constant_factor = 1, pi.rasterizer_state.depth_bias_slope_factor = 2, pi.rasterizer_state.depth_bias_clamp = 0.0008f;  // clamped: a lamp's own post still makes a shadow
    }
    pi.target_info.color_target_descriptions = shadow ? nullptr : &target;
    pi.target_info.num_color_targets = shadow ? 0 : 1;
    pi.target_info.depth_stencil_format = depth;
    pi.target_info.has_depth_stencil_target = true;
    SDL_GPUGraphicsPipeline* p = SDL_CreateGPUGraphicsPipeline(dev, &pi);
    require(p, shadow ? "pipeline das sombras" : "pipeline");
    return p;
}

void release_scene_gpu(SDL_GPUDevice* dev, SceneGpu& g) {
    if (g.instances) SDL_ReleaseGPUBuffer(dev, g.instances);
    g = SceneGpu{};
}

Uint32 instance_stride() { return sizeof(Instance); }
