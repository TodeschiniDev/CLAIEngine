// After the scene (shaders/post.frag): the scene is drawn into an image with room above 1 (half floats), then
// halved down a few times for the glow (bloom) and back up, then exposure + tone curve into the window or photo.
// Cost: 2 × LEVELS small passes + 1 full-screen pass.
#include "video_internal.h"

namespace {

constexpr SDL_GPUTextureFormat HDR = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;

struct PostUniforms {
    float how[4];    // step, threshold, bloom strength, exposure
    float texel[4];  // source's pixel size
};

SDL_GPUTexture* image(SDL_GPUDevice* dev, Uint32 w, Uint32 h) {
    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = HDR;
    ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    ti.width = w, ti.height = h, ti.layer_count_or_depth = 1, ti.num_levels = 1;
    SDL_GPUTexture* t = SDL_CreateGPUTexture(dev, &ti);
    require(t, "imagem da luz");
    return t;
}

SDL_GPUGraphicsPipeline* make_pipe(SDL_GPUDevice* dev, const PostGpu& p, SDL_GPUTextureFormat format, bool add) {
    SDL_GPUColorTargetDescription color{};
    color.format = format;
    if (add) {  // going up: each level added to the one above
        SDL_GPUColorTargetBlendState& m = color.blend_state;
        m.enable_blend = true;
        m.src_color_blendfactor = m.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        m.src_alpha_blendfactor = m.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        m.color_blend_op = m.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    }
    SDL_GPUGraphicsPipelineCreateInfo pi{};
    pi.vertex_shader = p.vs, pi.fragment_shader = p.fs;
    pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pi.target_info.color_target_descriptions = &color;
    pi.target_info.num_color_targets = 1;
    SDL_GPUGraphicsPipeline* pipe = SDL_CreateGPUGraphicsPipeline(dev, &pi);
    require(pipe, "pipeline da luz");
    return pipe;
}

void pass(SDL_GPUCommandBuffer* cmd, SDL_GPUGraphicsPipeline* pipe, SDL_GPUTexture* to, bool keep, SDL_GPUTexture* from,
          SDL_GPUTexture* glow, SDL_GPUSampler* sampler, Uint32 from_w, Uint32 from_h, float step, const Lighting& l) {
    SDL_GPUColorTargetInfo ct{};
    ct.texture = to, ct.load_op = keep ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_DONT_CARE, ct.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* rp = SDL_BeginGPURenderPass(cmd, &ct, 1, nullptr);
    SDL_BindGPUGraphicsPipeline(rp, pipe);
    SDL_GPUTextureSamplerBinding b[2] = {{from, sampler}, {glow ? glow : from, sampler}};
    SDL_BindGPUFragmentSamplers(rp, 0, b, 2);
    PostUniforms u{{step, l.bloom_threshold, l.bloom, l.exposure}, {1.0f / float(from_w), 1.0f / float(from_h), 0, 0}};
    SDL_PushGPUFragmentUniformData(cmd, 0, &u, sizeof u);
    SDL_DrawGPUPrimitives(rp, 3, 1, 0, 0);
    SDL_EndGPURenderPass(rp);
}

}  // namespace

SDL_GPUTextureFormat post_format() { return HDR; }

void load_post_gpu(SDL_GPUDevice* dev, PostGpu& p, const std::vector<unsigned char>& vert, const std::vector<unsigned char>& frag) {
    release_post_gpu(dev, p);
    SDL_GPUShaderCreateInfo si{};
    si.entrypoint = "main", si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    si.code = vert.data(), si.code_size = vert.size(), si.stage = SDL_GPU_SHADERSTAGE_VERTEX;
    p.vs = SDL_CreateGPUShader(dev, &si);
    si.code = frag.data(), si.code_size = frag.size(), si.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    si.num_uniform_buffers = 1, si.num_samplers = 2;
    p.fs = SDL_CreateGPUShader(dev, &si);
    require(p.vs && p.fs, "shaders da luz");
    SDL_GPUSamplerCreateInfo sc{};
    sc.min_filter = sc.mag_filter = SDL_GPU_FILTER_LINEAR;
    sc.address_mode_u = sc.address_mode_v = sc.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    p.sampler = SDL_CreateGPUSampler(dev, &sc);
    require(p.sampler, "amostrador da luz");
    p.down = make_pipe(dev, p, HDR, false), p.up = make_pipe(dev, p, HDR, true);
}

SDL_GPUTexture* post_scene_image(SDL_GPUDevice* dev, PostGpu& p, Uint32 w, Uint32 h) {
    if (p.scene && p.w == w && p.h == h) return p.scene;
    for (SDL_GPUTexture*& t : p.levels)
        if (t) SDL_ReleaseGPUTexture(dev, t), t = nullptr;
    if (p.scene) SDL_ReleaseGPUTexture(dev, p.scene);
    p.scene = image(dev, w, h), p.w = w, p.h = h;
    for (int i = 0; i < PostGpu::LEVELS; i++) {
        w = w > 2 ? w / 2 : 1, h = h > 2 ? h / 2 : 1;
        p.levels[i] = image(dev, w, h), p.level_w[i] = w, p.level_h[i] = h;
    }
    return p.scene;
}

void draw_post(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, PostGpu& p, SDL_GPUTexture* target, SDL_GPUTextureFormat format,
               const Lighting& l) {
    if (!p.final || format != p.final_format) {
        if (p.final) SDL_ReleaseGPUGraphicsPipeline(dev, p.final);
        p.final = make_pipe(dev, p, format, false), p.final_format = format;
    }
    const bool glow = l.bloom > 0;
    if (glow) {
        SDL_GPUTexture* from = p.scene;
        Uint32 fw = p.w, fh = p.h;
        for (int i = 0; i < PostGpu::LEVELS; i++) {
            pass(cmd, p.down, p.levels[i], false, from, nullptr, p.sampler, fw, fh, i == 0 ? 0.0f : 1.0f, l);
            from = p.levels[i], fw = p.level_w[i], fh = p.level_h[i];
        }
        for (int i = PostGpu::LEVELS - 1; i > 0; i--)
            pass(cmd, p.up, p.levels[i - 1], true, p.levels[i], nullptr, p.sampler, p.level_w[i], p.level_h[i], 2.0f, l);
    }
    Lighting none = l;
    if (!glow) none.bloom = 0;
    pass(cmd, p.final, target, false, p.scene, glow ? p.levels[0] : p.scene, p.sampler, p.w, p.h, 3.0f, none);
}

void release_post_gpu(SDL_GPUDevice* dev, PostGpu& p) {
    for (SDL_GPUGraphicsPipeline* g : {p.down, p.up, p.final})
        if (g) SDL_ReleaseGPUGraphicsPipeline(dev, g);
    for (SDL_GPUTexture* t : p.levels)
        if (t) SDL_ReleaseGPUTexture(dev, t);
    if (p.scene) SDL_ReleaseGPUTexture(dev, p.scene);
    if (p.sampler) SDL_ReleaseGPUSampler(dev, p.sampler);
    for (SDL_GPUShader* s : {p.vs, p.fs})
        if (s) SDL_ReleaseGPUShader(dev, s);
    p = PostGpu{};
}
