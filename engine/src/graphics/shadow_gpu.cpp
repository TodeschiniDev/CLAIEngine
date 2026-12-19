// Sun shadows: before the scene, what the sun sees around the camera target goes into a depth image (the
// shadow map); the scene shaders then ask it whether the sun reaches each point (lighting.glsl).
#include "video_internal.h"
#include <algorithm>
#include <iterator>
#include <cmath>

namespace {

constexpr Uint32 SIZE = SHADOW_SIZE;  // pixels of the map: 80 m / 4096 = 2 cm per pixel
constexpr Uint32 TILE = SIZE / 4;   // each lamp's square, 4 in a row under the sun's part (only made when there are lamps)
constexpr float HALF = 40, DEPTH = 150;  // meters around the target; how far along the sun
// Rain: the pieces seen from straight above (not the ground, not the characters), a square under the lamps' rows,
// 120 m wide (12 cm a pixel). What it covers stays dry (lighting.glsl, wet.glsl). Beside it, the ground alone from
// above: where it is lower than around, more water. Only drawn when the ground is wet.
constexpr Uint32 RAIN = 1024, RAIN_AT = SIZE + 3 * TILE;
constexpr float RAIN_HALF = 60, RAIN_SLACK = 0.08f;  // m: a point this near under a piece's top is on it

SDL_GPUTextureFormat map_format(SDL_GPUDevice* dev) {
    const auto use = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    for (auto f : {SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTUREFORMAT_D16_UNORM})
        if (SDL_GPUTextureSupportsFormat(dev, f, SDL_GPU_TEXTURETYPE_2D, use)) return f;
    return SDL_GPU_TEXTUREFORMAT_D16_UNORM;
}

void ensure_map(SDL_GPUDevice* dev, ShadowGpu& s, Uint32 height) {
    if (s.map && s.height >= height) return;
    if (s.map) SDL_ReleaseGPUTexture(dev, s.map), SDL_ReleaseGPUSampler(dev, s.sampler);
    s.height = height;
    s.format = map_format(dev);
    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = s.format;
    ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    ti.width = SIZE, ti.height = height, ti.layer_count_or_depth = 1, ti.num_levels = 1;
    s.map = SDL_CreateGPUTexture(dev, &ti);
    SDL_GPUSamplerCreateInfo ai{};
    ai.min_filter = ai.mag_filter = SDL_GPU_FILTER_LINEAR;  // the card blends 4 answers: softer edges
    ai.address_mode_u = ai.address_mode_v = ai.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    ai.enable_compare = true, ai.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    s.sampler = SDL_CreateGPUSampler(dev, &ai);
    require(s.map && s.sampler, "mapa de sombras");
}

}  // namespace

Mat4 sun_view_projection(const float center[3], const float way[3], float half, Uint32 size) {
    const float sun[3] = {way[0] * DEPTH, way[1] * DEPTH, way[2] * DEPTH}, origin[3] = {0, 0, 0};
    const Mat4 look = Mat4::look_at(sun, origin);  // fixed turn: only the place moves
    // Where the target falls in the sun's view, rounded to whole map pixels: shadows do not shimmer as it moves.
    const float* m = look.m;
    const float x = m[0] * center[0] + m[4] * center[1] + m[8] * center[2] + m[12];
    const float y = m[1] * center[0] + m[5] * center[1] + m[9] * center[2] + m[13];
    const float z = m[2] * center[0] + m[6] * center[1] + m[10] * center[2] + m[14];
    const float texel = 2 * half / float(size), at[3] = {-std::round(x / texel) * texel, -std::round(y / texel) * texel, 0};
    const float none[4] = {0, 0, 0, 1};
    return Mat4::orthographic(half, -z - DEPTH, -z + DEPTH) * Mat4::object(at, none, 1) * look;
}

void rain_place(const ShadowGpu& s, float out[4]) {
    out[0] = float(RAIN_AT) / float(s.height), out[1] = float(RAIN) / float(s.height), out[2] = float(RAIN) / float(SIZE);
    out[3] = s.rain ? RAIN_SLACK / (2 * DEPTH) : 0;
}

// What a lamp sees: its cone and a little more.
Mat4 lamp_view_projection(const Lighting::Lamp& l) {
    float to[3] = {l.at[0] + l.way[0], l.at[1] + l.way[1], l.at[2] + l.way[2]};
    if (std::fabs(l.way[1]) > 0.99f) to[2] += 0.05f;  // straight down has no "up" on its screen
    return Mat4::perspective(std::min(2 * l.angle + 0.12f, 2.7f), 1, l.skip, l.range) * Mat4::look_at(l.at, to);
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
                                          const float center[3], const Lighting& light) {
    const size_t lamps = std::min(light.lamps.size(), size_t(Lighting::MOST_LAMPS));
    s.rain = light.wet > 0;
    ensure_map(dev, s, s.rain ? RAIN_AT + RAIN : lamps ? SIZE + 3 * TILE : SIZE);
    s.vp = sun_view_projection(center, light.sun_way, HALF, SIZE);
    if (scene_vs != s.scene_vs) {  // the scene shaders were (re)loaded
        if (s.scene_pipe) SDL_ReleaseGPUGraphicsPipeline(dev, s.scene_pipe);
        s.scene_pipe = scene_pipeline(dev, scene_vs, s.fs, SDL_GPU_TEXTUREFORMAT_INVALID, s.format);
        s.scene_vs = scene_vs;
    }
    std::vector<DrawItem> solid;  // without what casts no shadow (a copy only in the few frames that have any)
    const bool all = std::all_of(scene.begin(), scene.end(), [](const DrawItem& d) { return d.shadow; });
    if (!all) std::copy_if(scene.begin(), scene.end(), std::back_inserter(solid), [](const DrawItem& d) { return d.shadow; });
    const SceneBatch batch = prepare_scene(dev, cmd, s.instances, meshes, s.vp, all ? scene : solid);
    SceneBatch lit[Lighting::MOST_LAMPS];  // what each lamp sees
    for (size_t k = 0; k < lamps; k++)
        s.lamp_vp[k] = lamp_view_projection(light.lamps[k]), lit[k] = prepare_scene(dev, cmd, s.lamp_instances[k], meshes, s.lamp_vp[k], all ? scene : solid);
    SceneBatch roofs, floor;  // what keeps the rain off; the ground
    if (s.rain) {
        static const float above[3] = {0, 0.99995f, 0.01f};  // straight down has no "up" on its screen
        s.rain_vp = sun_view_projection(center, above, RAIN_HALF, RAIN);
        std::vector<DrawItem> pieces;
        std::copy_if(scene.begin(), scene.end(), std::back_inserter(pieces), [](const DrawItem& d) { return d.shadow && !d.ground; });
        roofs = prepare_scene(dev, cmd, s.rain_instances, meshes, s.rain_vp, pieces);
        pieces.clear();
        std::copy_if(scene.begin(), scene.end(), std::back_inserter(pieces), [](const DrawItem& d) { return d.ground; });
        floor = prepare_scene(dev, cmd, s.ground_instances, meshes, s.rain_vp, pieces);
    }
    SDL_GPUDepthStencilTargetInfo pt{};
    pt.texture = s.map, pt.clear_depth = 1;
    pt.load_op = SDL_GPU_LOADOP_CLEAR, pt.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* rp = SDL_BeginGPURenderPass(cmd, nullptr, 0, &pt);
    auto view_from = [&](const SceneGpu& from, const SceneBatch& b, const Mat4& vp, Uint32 x, Uint32 y, Uint32 size, bool people = true) {
        const SDL_GPUViewport place{float(x), float(y), float(size), float(size), 0, 1};
        const SDL_Rect inside{int(x), int(y), int(size), int(size)};
        SDL_BindGPUGraphicsPipeline(rp, s.scene_pipe);
        SDL_SetGPUViewport(rp, &place), SDL_SetGPUScissor(rp, &inside);
        draw_scene(rp, cmd, from, meshes, b, vp, nullptr, nullptr);
        if (characters && people) draw_skinned_shadow(dev, rp, cmd, skinned_gpu, skinned, vp, s.fs, s.format);
    };
    view_from(s.instances, batch, s.vp, 0, 0, SIZE);
    for (size_t k = 0; k < lamps; k++) view_from(s.lamp_instances[k], lit[k], s.lamp_vp[k], Uint32(k % 4) * TILE, SIZE + Uint32(k / 4) * TILE, TILE);
    if (s.rain) view_from(s.rain_instances, roofs, s.rain_vp, 0, RAIN_AT, RAIN, false), view_from(s.ground_instances, floor, s.rain_vp, RAIN, RAIN_AT, RAIN, false);
    SDL_EndGPURenderPass(rp);
    return {s.map, s.sampler};
}

void release_shadow_gpu(SDL_GPUDevice* dev, ShadowGpu& s) {
    release_scene_gpu(dev, s.instances);
    for (SceneGpu& g : s.lamp_instances) release_scene_gpu(dev, g);
    release_scene_gpu(dev, s.rain_instances), release_scene_gpu(dev, s.ground_instances);
    if (s.scene_pipe) SDL_ReleaseGPUGraphicsPipeline(dev, s.scene_pipe);
    if (s.map) SDL_ReleaseGPUTexture(dev, s.map);
    if (s.sampler) SDL_ReleaseGPUSampler(dev, s.sampler);
    if (s.fs) SDL_ReleaseGPUShader(dev, s.fs);
    s = ShadowGpu{};
}
