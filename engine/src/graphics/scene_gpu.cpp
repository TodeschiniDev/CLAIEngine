// Scene drawing in batches: one draw call per mesh with all of its objects at once (instancing).
// Objects outside the camera view are skipped (frustum culling) before anything goes to the GPU.
#include "video_internal.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace {

struct Instance {
    float model[16];
    float color[4];  // a = glow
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
                         const Mat4& vp, const std::vector<DrawItem>& scene) {
    SceneBatch b;
    float planes[5][4];
    view_planes(vp, planes);
    std::vector<size_t> keep;
    keep.reserve(scene.size());
    for (size_t i = 0; i < scene.size(); i++) {
        const DrawItem& d = scene[i];
        if (d.mesh < 0 || d.mesh >= int(meshes.size()) || !meshes[size_t(d.mesh)].vb) continue;
        const float* m = d.model.m;
        const float scale = std::sqrt(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]);
        const float center[3] = {m[12], m[13], m[14]};
        if (visible(planes, center, meshes[size_t(d.mesh)].radius * scale)) keep.push_back(i);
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
        out[k].color[0] = d.color[0], out[k].color[1] = d.color[1], out[k].color[2] = d.color[2], out[k].color[3] = d.glow;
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
                const SceneBatch& b, const Mat4& vp) {
    SDL_PushGPUVertexUniformData(cmd, 0, vp.m, sizeof vp.m);
    Uint32 first = 0;
    for (const auto& [mesh, count] : b.groups) {
        const GpuMesh& mg = meshes[size_t(mesh)];
        SDL_GPUBufferBinding bv[2] = {{mg.vb, 0}, {g.instances, Uint32(first * sizeof(Instance))}};
        SDL_GPUBufferBinding bi{mg.ib, 0};
        SDL_BindGPUVertexBuffers(rp, 0, bv, 2);
        SDL_BindGPUIndexBuffer(rp, &bi, SDL_GPU_INDEXELEMENTSIZE_32BIT);
        SDL_DrawGPUIndexedPrimitives(rp, mg.index_count, count, 0, 0, 0);
        first += count;
    }
}

void release_scene_gpu(SDL_GPUDevice* dev, SceneGpu& g) {
    if (g.instances) SDL_ReleaseGPUBuffer(dev, g.instances);
    g = SceneGpu{};
}

Uint32 instance_stride() { return sizeof(Instance); }
