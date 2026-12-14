// Sun shadows: before the scene, what the sun sees around the camera target goes into a depth image (the
// shadow map); the scene shaders then ask it whether the sun reaches each point (lighting.glsl).
#include "video_internal.h"
#include <algorithm>
#include <iterator>
#include <cmath>

namespace {

constexpr Uint32 SIZE = 2048;       // pixels of the map: 80 m / 2048 = 4 cm per pixel
constexpr float HALF = 40, DEPTH = 150;  // meters around the target; how far along the sun

SDL_GPUTextureFormat map_format(SDL_GPUDevice* dev) {
    const auto use = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    for (auto f : {SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTUREFORMAT_D16_UNORM})
        if (SDL_GPUTextureSupportsFormat(dev, f, SDL_GPU_TEXTURETYPE_2D, use)) return f;
    return SDL_GPU_TEXTUREFORMAT_D16_UNORM;
}

void ensure_map(SDL_GPUDevice* dev, ShadowGpu& s) {
    if (s.map) return;
    s.format = map_format(dev);
    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = s.format;
    ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    ti.width = ti.height = SIZE, ti.layer_count_or_depth = 1, ti.num_levels = 1;
    s.map = SDL_CreateGPUTexture(dev, &ti);
    SDL_GPUSamplerCreateInfo ai{};
    ai.min_filter = ai.mag_filter = SDL_GPU_FILTER_LINEAR;  // the card blends 4 answers: softer edges
    ai.address_mode_u = ai.address_mode_v = ai.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    ai.enable_compare = true, ai.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    s.sampler = SDL_CreateGPUSampler(dev, &ai);
    require(s.map && s.sampler, "mapa de sombras");
}

}  // namespace

Mat4 sun_view_projection(const float center[3]) {
    const float sun[3] = {SUN_DIRECTION[0] * DEPTH, SUN_DIRECTION[1] * DEPTH, SUN_DIRECTION[2] * DEPTH}, origin[3] = {0, 0, 0};
    const Mat4 look = Mat4::look_at(sun, origin);  // fixed turn: only the place moves
    // Where the target falls in the sun's view, rounded to whole map pixels: shadows do not shimmer as it moves.
    const float* m = look.m;
    const float x = m[0] * center[0] + m[4] * center[1] + m[8] * center[2] + m[12];
    const float y = m[1] * center[0] + m[5] * center[1] + m[9] * center[2] + m[13];
    const float z = m[2] * center[0] + m[6] * center[1] + m[10] * center[2] + m[14];
    const float texel = 2 * HALF / SIZE, at[3] = {-std::round(x / texel) * texel, -std::round(y / texel) * texel, 0};
    const float none[4] = {0, 0, 0, 1};
    return Mat4::orthographic(HALF, -z - DEPTH, -z + DEPTH) * Mat4::object(at, none, 1) * look;
}

void load_shadow_shader(SDL_GPUDevice* dev, ShadowGpu& s, const std::vector<unsigned char>& frag) {
    SDL_GPUShaderCreateInfo si{};
    si.entrypoint = "main", si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    si.code = frag.data(), si.code_size = frag.size(), si.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    SDL_GPUShader* fs = SDL_CreateGPUShader(dev, &si);
    require(fs, "shader das sombras");
    release_shadow_gpu(dev, s);
    s.fs = fs;
}

SDL_GPUTextureSamplerBinding draw_shadows(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, ShadowGpu& s, SDL_GPUShader* scene_vs,
                                          const std::vector<GpuMesh>& meshes, const std::vector<DrawItem>& scene,
                                          SkinnedGpu& skinned_gpu, const std::vector<SkinnedItem>& skinned, bool characters,
                                          const float center[3]) {
    ensure_map(dev, s);
    s.vp = sun_view_projection(center);
    if (scene_vs != s.scene_vs) {  // the scene shaders were (re)loaded
        if (s.scene_pipe) SDL_ReleaseGPUGraphicsPipeline(dev, s.scene_pipe);
        s.scene_pipe = scene_pipeline(dev, scene_vs, s.fs, SDL_GPU_TEXTUREFORMAT_INVALID, s.format);
        s.scene_vs = scene_vs;
    }
    std::vector<DrawItem> solid;  // without what casts no shadow (a copy only in the few frames that have any)
    const bool all = std::all_of(scene.begin(), scene.end(), [](const DrawItem& d) { return d.shadow; });
    if (!all) std::copy_if(scene.begin(), scene.end(), std::back_inserter(solid), [](const DrawItem& d) { return d.shadow; });
    const SceneBatch batch = prepare_scene(dev, cmd, s.instances, meshes, s.vp, all ? scene : solid);
    SDL_GPUDepthStencilTargetInfo pt{};
    pt.texture = s.map, pt.clear_depth = 1;
    pt.load_op = SDL_GPU_LOADOP_CLEAR, pt.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* rp = SDL_BeginGPURenderPass(cmd, nullptr, 0, &pt);
    SDL_BindGPUGraphicsPipeline(rp, s.scene_pipe);
    draw_scene(rp, cmd, s.instances, meshes, batch, s.vp, nullptr, nullptr);
    if (characters) draw_skinned_shadow(dev, rp, cmd, skinned_gpu, skinned, s.vp, s.fs, s.format);
    SDL_EndGPURenderPass(rp);
    return {s.map, s.sampler};
}

void release_shadow_gpu(SDL_GPUDevice* dev, ShadowGpu& s) {
    release_scene_gpu(dev, s.instances);
    if (s.scene_pipe) SDL_ReleaseGPUGraphicsPipeline(dev, s.scene_pipe);
    if (s.map) SDL_ReleaseGPUTexture(dev, s.map);
    if (s.sampler) SDL_ReleaseGPUSampler(dev, s.sampler);
    if (s.fs) SDL_ReleaseGPUShader(dev, s.fs);
    s = ShadowGpu{};
}
