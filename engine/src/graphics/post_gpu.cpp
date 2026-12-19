// After the scene (shaders/post.frag): the scene is drawn into an image with room above 1 (half floats), then
// halved down a few times for the glow (bloom) and back up, then exposure + tone curve into the window or photo.
// Corner shade (ambient occlusion) from the scene's depth at half size, blurred, applied in the final pass.
// Cost: 2 × LEVELS small passes, 2 half-size passes (12 + 16 depth reads a pixel) + 1 full-screen pass.
#include "video_internal.h"
#include <cstring>

namespace {

constexpr SDL_GPUTextureFormat HDR = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT, LDR = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

struct PostUniforms {
    float how[4];    // step, threshold, bloom strength, exposure
    float texel[4];  // source's pixel size
    float view[4];   // half the view's width and height at 1 m, near, far
    float ao[4];     // reach (m), strength
    float sky[4], horizon[4], sun[4], sun_color[4];
    float right[4], up[4], ahead[4];  // the camera's sides
    float eye[4];  // place; wet ground
    float grade[4];  // color strength, sun shafts
    float vp[16];
    float rain_vp[16], rain[4];
    float beacon[3][4];  // as in light_gpu.h: place and range, way and cone, color and strength
};

SDL_GPUTexture* image(SDL_GPUDevice* dev, Uint32 w, Uint32 h, SDL_GPUTextureFormat format = HDR) {
    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = format;
    ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    ti.width = w, ti.height = h, ti.layer_count_or_depth = 1, ti.num_levels = 1;
    SDL_GPUTexture* t = SDL_CreateGPUTexture(dev, &ti);
    require(t, "imagem da luz");
    return t;
}

// add: onto what is there. behind: only where the scene left it see-through (its alpha under 1).
SDL_GPUGraphicsPipeline* make_pipe(SDL_GPUDevice* dev, const PostGpu& p, SDL_GPUTextureFormat format, bool add, bool behind = false) {
    SDL_GPUColorTargetDescription color{};
    color.format = format;
    if (behind) {
        SDL_GPUColorTargetBlendState& m = color.blend_state;
        m.enable_blend = true;
        m.src_color_blendfactor = m.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA;
        m.dst_color_blendfactor = m.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        m.color_blend_op = m.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    } else if (add) {  // going up: each level added to the one above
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

// 'images': what the shader reads (source, glow, shade, depth; null: the source again), each with its sampler.
void pass(SDL_GPUCommandBuffer* cmd, SDL_GPUGraphicsPipeline* pipe, SDL_GPUTexture* to, bool keep, SDL_GPUTextureSamplerBinding b[5],
          Uint32 from_w, Uint32 from_h, float step, const Lighting& l, const PostView& v) {
    SDL_GPUColorTargetInfo ct{};
    ct.texture = to, ct.load_op = keep ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_DONT_CARE, ct.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* rp = SDL_BeginGPURenderPass(cmd, &ct, 1, nullptr);
    SDL_BindGPUGraphicsPipeline(rp, pipe);
    for (int i = 1; i < 5; i++)
        if (!b[i].texture) b[i] = b[0];  // fills the place; not read (rain: its slack 0)
    SDL_BindGPUFragmentSamplers(rp, 0, b, 5);
    PostUniforms u{{step, l.bloom_threshold, l.bloom, l.exposure},
                   {1.0f / float(from_w), 1.0f / float(from_h), 0, 0},
                   {v.half_wide, v.half_tall, v.near, v.far},
                   {l.ao_size, v.depth ? l.ao : 0, l.clouds, 0},
                   {l.sky[0], l.sky[1], l.sky[2], l.ambient_light},
                   {l.fog[0], l.fog[1], l.fog[2], l.far_hills},
                   {l.sun_way[0], l.sun_way[1], l.sun_way[2], l.sun},
                   {l.sun_color[0], l.sun_color[1], l.sun_color[2], 0},
                   {v.right[0], v.right[1], v.right[2], 0},
                   {v.up[0], v.up[1], v.up[2], 0},
                   {v.ahead[0], v.ahead[1], v.ahead[2], 0},
                   {v.eye[0], v.eye[1], v.eye[2], v.depth ? l.wet : 0},
                   {l.saturation, v.depth ? l.shafts : 0, 0, 0},
                   {}};
    std::memcpy(u.vp, v.vp, sizeof u.vp), std::memcpy(u.rain_vp, v.rain_vp, sizeof u.rain_vp);
    for (int i = 0; i < 4; i++) u.rain[i] = v.rain.texture && v.depth ? v.rain_place[i] : 0;
    for (int i = 0; i < 3 && l.has_beacon && v.depth; i++) u.beacon[0][i] = l.beacon_pos[i], u.beacon[1][i] = l.beacon_dir[i], u.beacon[2][i] = l.beacon_color[i];
    u.beacon[0][3] = l.beacon_range, u.beacon[1][3] = l.beacon_cos, u.beacon[2][3] = l.has_beacon && v.depth ? l.beacon_intensity * l.beacon_air : 0;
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
    si.num_uniform_buffers = 1, si.num_samplers = 5;
    p.fs = SDL_CreateGPUShader(dev, &si);
    require(p.vs && p.fs, "shaders da luz");
    SDL_GPUSamplerCreateInfo sc{};
    sc.min_filter = sc.mag_filter = SDL_GPU_FILTER_LINEAR;
    sc.address_mode_u = sc.address_mode_v = sc.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    p.sampler = SDL_CreateGPUSampler(dev, &sc);
    sc.min_filter = sc.mag_filter = SDL_GPU_FILTER_NEAREST;  // depth: never blended
    p.nearest = SDL_CreateGPUSampler(dev, &sc);
    require(p.sampler && p.nearest, "amostrador da luz");
    p.down = make_pipe(dev, p, HDR, false), p.up = make_pipe(dev, p, HDR, true), p.sky = make_pipe(dev, p, HDR, false, true);
}

SDL_GPUTexture* post_scene_image(SDL_GPUDevice* dev, PostGpu& p, Uint32 w, Uint32 h) {
    if (p.scene && p.w == w && p.h == h) return p.scene;
    for (SDL_GPUTexture*& t : p.levels)
        if (t) SDL_ReleaseGPUTexture(dev, t), t = nullptr;
    for (SDL_GPUTexture*& t : p.shade)
        if (t) SDL_ReleaseGPUTexture(dev, t), t = nullptr;
    if (p.toned) SDL_ReleaseGPUTexture(dev, p.toned), p.toned = nullptr;
    if (p.scene) SDL_ReleaseGPUTexture(dev, p.scene);
    p.scene = image(dev, w, h), p.w = w, p.h = h;
    p.shade_w = w > 2 ? w / 2 : 1, p.shade_h = h > 2 ? h / 2 : 1;
    for (SDL_GPUTexture*& t : p.shade) t = image(dev, p.shade_w, p.shade_h);
    for (int i = 0; i < PostGpu::LEVELS; i++) {
        w = w > 2 ? w / 2 : 1, h = h > 2 ? h / 2 : 1;
        p.levels[i] = image(dev, w, h), p.level_w[i] = w, p.level_h[i] = h;
    }
    return p.scene;
}

void draw_post(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, PostGpu& p, SDL_GPUTexture* target, SDL_GPUTextureFormat format,
               Uint32 out_w, Uint32 out_h, const Lighting& l, const PostView& v) {
    if (!p.final || format != p.final_format) {
        if (p.final) SDL_ReleaseGPUGraphicsPipeline(dev, p.final);
        p.final = make_pipe(dev, p, format, false), p.final_format = format;
    }
    const bool glow = l.bloom > 0, shade = l.ao > 0 && v.depth;
    {
        SDL_GPUTextureSamplerBinding b[5] = {{p.levels[0], p.sampler}};  // reads nothing
        pass(cmd, p.sky, p.scene, true, b, p.w, p.h, 6.0f, l, v);
    }
    if (glow) {
        SDL_GPUTexture* from = p.scene;
        Uint32 fw = p.w, fh = p.h;
        for (int i = 0; i < PostGpu::LEVELS; i++) {
            SDL_GPUTextureSamplerBinding b[5] = {{from, p.sampler}};
            pass(cmd, p.down, p.levels[i], false, b, fw, fh, i == 0 ? 0.0f : 1.0f, l, v);
            from = p.levels[i], fw = p.level_w[i], fh = p.level_h[i];
        }
        for (int i = PostGpu::LEVELS - 1; i > 0; i--) {
            SDL_GPUTextureSamplerBinding b[5] = {{p.levels[i], p.sampler}};
            pass(cmd, p.up, p.levels[i - 1], true, b, p.level_w[i], p.level_h[i], 2.0f, l, v);
        }
    }
    if (shade) {
        SDL_GPUTextureSamplerBinding a[5] = {{v.depth, p.nearest}};
        pass(cmd, p.down, p.shade[0], false, a, p.w, p.h, 4.0f, l, v);
        SDL_GPUTextureSamplerBinding b[5] = {{p.shade[0], p.sampler}, {v.depth, p.nearest}};
        pass(cmd, p.down, p.shade[1], false, b, p.shade_w, p.shade_h, 5.0f, l, v);
    }
    Lighting off = l;
    if (!glow) off.bloom = 0;
    if (!shade) off.ao = 0;
    SDL_GPUTextureSamplerBinding b[5] = {{p.scene, p.sampler}, {glow ? p.levels[0] : nullptr, p.sampler}, {shade ? p.shade[1] : nullptr, p.sampler}, {v.depth, p.nearest}, v.rain};
    if (l.smooth <= 0 && p.w == out_w && p.h == out_h) return pass(cmd, p.final, target, false, b, p.w, p.h, 3.0f, off, v);
    // Edges are smoothed on the finished colors (a bright lamp's edge is only soft after the tone curve), and a larger
    // picture is brought down to the screen.
    if (!p.tone) p.tone = make_pipe(dev, p, LDR, false);
    if (!p.toned) p.toned = image(dev, p.w, p.h, LDR);
    pass(cmd, p.tone, p.toned, false, b, p.w, p.h, 3.0f, off, v);
    SDL_GPUTextureSamplerBinding t[5] = {{p.toned, p.sampler}};
    off.bloom_threshold = l.smooth, off.bloom = float(p.w) / float(out_w);
    pass(cmd, p.final, target, false, t, p.w, p.h, 7.0f, off, v);
}

void release_post_gpu(SDL_GPUDevice* dev, PostGpu& p) {
    for (SDL_GPUGraphicsPipeline* g : {p.down, p.up, p.final, p.sky, p.tone})
        if (g) SDL_ReleaseGPUGraphicsPipeline(dev, g);
    for (SDL_GPUTexture* t : p.levels)
        if (t) SDL_ReleaseGPUTexture(dev, t);
    for (SDL_GPUTexture* t : p.shade)
        if (t) SDL_ReleaseGPUTexture(dev, t);
    for (SDL_GPUTexture* t : {p.scene, p.toned})
        if (t) SDL_ReleaseGPUTexture(dev, t);
    for (SDL_GPUSampler* x : {p.sampler, p.nearest})
        if (x) SDL_ReleaseGPUSampler(dev, x);
    for (SDL_GPUShader* s : {p.vs, p.fs})
        if (s) SDL_ReleaseGPUShader(dev, s);
    p = PostGpu{};
}
