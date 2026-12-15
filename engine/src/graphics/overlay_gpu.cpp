// Texto e barras por cima da cena: segundo passo de desenho, 2D, com transparencia, letras vindas do atlas.
#include "video_internal.h"
#include "image.h"
#include <cstring>

void load_overlay_gpu(SDL_GPUDevice* dev, OverlayGpu& t, const std::vector<unsigned char>& vert,
                       const std::vector<unsigned char>& frag, const Font& font) {
    release_overlay_gpu(dev, t);
    SDL_GPUShaderCreateInfo si{};
    si.entrypoint = "main", si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    si.code = vert.data(), si.code_size = vert.size(), si.stage = SDL_GPU_SHADERSTAGE_VERTEX, si.num_uniform_buffers = 1;
    t.vs = SDL_CreateGPUShader(dev, &si);
    si.code = frag.data(), si.code_size = frag.size(), si.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    si.num_uniform_buffers = 0, si.num_samplers = 1;
    t.fs = SDL_CreateGPUShader(dev, &si);
    require(t.vs && t.fs, "shaders da tela");

    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = SDL_GPU_TEXTUREFORMAT_R8_UNORM, ti.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    ti.width = ti.height = Font::ATLAS_SIZE, ti.layer_count_or_depth = 1, ti.num_levels = 1;
    t.atlas = SDL_CreateGPUTexture(dev, &ti);
    SDL_GPUSamplerCreateInfo ai{};
    ai.min_filter = ai.mag_filter = SDL_GPU_FILTER_LINEAR;
    ai.address_mode_u = ai.address_mode_v = ai.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    t.sampler = SDL_CreateGPUSampler(dev, &ai);
    require(t.atlas && t.sampler, "atlas da fonte");

    const Uint32 len = Uint32(font.image().size());
    SDL_GPUTransferBufferCreateInfo bi{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, len, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev, &bi);
    std::memcpy(SDL_MapGPUTransferBuffer(dev, tb, false), font.image().data(), len);
    SDL_UnmapGPUTransferBuffer(dev, tb);
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureTransferInfo from{};
    from.transfer_buffer = tb;
    SDL_GPUTextureRegion to{};
    to.texture = t.atlas, to.w = to.h = Font::ATLAS_SIZE, to.d = 1;
    SDL_UploadToGPUTexture(cp, &from, &to, false);
    SDL_EndGPUCopyPass(cp);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_WaitForGPUIdle(dev);
    SDL_ReleaseGPUTransferBuffer(dev, tb);
}

namespace {

SDL_GPUGraphicsPipeline* make_pipeline(SDL_GPUDevice* dev, SDL_GPUShader* vs, SDL_GPUShader* fs, SDL_GPUTextureFormat format) {
    SDL_GPUVertexBufferDescription vbd{0, sizeof(Font::Vertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
    SDL_GPUVertexAttribute atr[3] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, 0},
                                     {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, 8},
                                     {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 16}};
    SDL_GPUColorTargetDescription color{};
    color.format = format;
    SDL_GPUColorTargetBlendState& m = color.blend_state;
    m.enable_blend = true;
    m.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA, m.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    m.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE, m.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    m.color_blend_op = m.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    SDL_GPUGraphicsPipelineCreateInfo pi{};
    pi.vertex_shader = vs, pi.fragment_shader = fs;
    pi.vertex_input_state = {&vbd, 1, atr, 3};
    pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pi.target_info.color_target_descriptions = &color;
    pi.target_info.num_color_targets = 1;
    SDL_GPUGraphicsPipeline* p = SDL_CreateGPUGraphicsPipeline(dev, &pi);
    require(p, "pipeline da tela");
    return p;
}

void pipeline(SDL_GPUDevice* dev, OverlayGpu& t, SDL_GPUTextureFormat format) {
    if (t.pipe && format == t.pipe_format) return;
    for (SDL_GPUGraphicsPipeline* p : {t.pipe, t.picture_pipe})
        if (p) SDL_ReleaseGPUGraphicsPipeline(dev, p);
    t.pipe = make_pipeline(dev, t.vs, t.fs, format);
    t.picture_pipe = t.picture_fs ? make_pipeline(dev, t.vs, t.picture_fs, format) : nullptr;
    t.pipe_format = format;
}

// The picture's texture, read and sent to the card the first time (nullptr: no such file).
SDL_GPUTexture* picture(SDL_GPUDevice* dev, OverlayGpu& t, const std::string& file) {
    auto it = t.pictures.find(file);
    if (it != t.pictures.end()) return it->second;
    SDL_GPUTexture*& tex = t.pictures[file];
    const Image img = read_png(t.picture_folder + "/" + file);
    if (img.width <= 0) return tex = nullptr;
    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, ti.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    ti.width = Uint32(img.width), ti.height = Uint32(img.height), ti.layer_count_or_depth = 1, ti.num_levels = 1;
    tex = SDL_CreateGPUTexture(dev, &ti);
    require(tex, "imagem da tela");
    const Uint32 len = Uint32(img.rgba.size());
    SDL_GPUTransferBufferCreateInfo bi{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, len, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev, &bi);
    std::memcpy(SDL_MapGPUTransferBuffer(dev, tb, false), img.rgba.data(), len);
    SDL_UnmapGPUTransferBuffer(dev, tb);
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureTransferInfo from{};
    from.transfer_buffer = tb;
    SDL_GPUTextureRegion to{};
    to.texture = tex, to.w = Uint32(img.width), to.h = Uint32(img.height), to.d = 1;
    SDL_UploadToGPUTexture(cp, &from, &to, false);
    SDL_EndGPUCopyPass(cp);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_WaitForGPUIdle(dev);
    SDL_ReleaseGPUTransferBuffer(dev, tb);
    return tex;
}

}  // namespace

void draw_overlay(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, OverlayGpu& t, SDL_GPUTexture* target,
                   SDL_GPUTextureFormat format, Uint32 l, Uint32 a, const Overlay& overlay, const Font& font) {
    std::vector<Font::Vertex> v;
    for (const Overlay::Rect& r : overlay.rects) Font::add_rect(v, r.x, r.y, r.l, r.a, r.color);
    const Uint32 under = Uint32(v.size());  // the rects: drawn before the pictures, the texts after
    std::vector<SDL_GPUTexture*> pics;
    for (const Overlay::Picture& p : overlay.pictures) {
        SDL_GPUTexture* tex = t.picture_fs ? picture(dev, t, p.file) : nullptr;
        if (!tex) continue;
        pics.push_back(tex);
        Font::Vertex a{p.x, p.y, 0, 0, {p.color[0], p.color[1], p.color[2], p.color[3]}}, b = a, c = a, d = a;
        b.x += p.l, b.u = 1, c.x += p.l, c.y += p.a, c.u = c.v = 1, d.y += p.a, d.v = 1;
        v.insert(v.end(), {a, b, c, a, c, d});
    }
    for (const Overlay::Text& x : overlay.texts) font.write(v, x.text, x.x, x.y, x.size, x.color);
    if (v.empty()) return;
    pipeline(dev, t, format);
    const Uint32 len = Uint32(v.size() * sizeof(Font::Vertex));
    if (len > t.vb_size) {
        if (t.vb) SDL_ReleaseGPUBuffer(dev, t.vb);
        SDL_GPUBufferCreateInfo bi{SDL_GPU_BUFFERUSAGE_VERTEX, len, 0};
        t.vb = SDL_CreateGPUBuffer(dev, &bi);
        require(t.vb, "memoria da tela");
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
    SDL_ReleaseGPUTransferBuffer(dev, tb);  // o SDL so solta depois que a placa usar

    SDL_GPUColorTargetInfo ct{};
    ct.texture = target, ct.load_op = SDL_GPU_LOADOP_LOAD, ct.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* rp = SDL_BeginGPURenderPass(cmd, &ct, 1, nullptr);
    SDL_BindGPUGraphicsPipeline(rp, t.pipe);
    const float size[2] = {float(l), float(a)};
    SDL_PushGPUVertexUniformData(cmd, 0, size, sizeof size);
    SDL_GPUTextureSamplerBinding tsb{t.atlas, t.sampler};
    SDL_BindGPUFragmentSamplers(rp, 0, &tsb, 1);
    SDL_GPUBufferBinding bv{t.vb, 0};
    SDL_BindGPUVertexBuffers(rp, 0, &bv, 1);
    const Uint32 texts = under + Uint32(pics.size()) * 6;
    if (under) SDL_DrawGPUPrimitives(rp, under, 1, 0, 0);
    if (!pics.empty()) {
        SDL_BindGPUGraphicsPipeline(rp, t.picture_pipe);
        SDL_PushGPUVertexUniformData(cmd, 0, size, sizeof size);
        for (size_t i = 0; i < pics.size(); i++) {
            SDL_GPUTextureSamplerBinding pb{pics[i], t.sampler};
            SDL_BindGPUFragmentSamplers(rp, 0, &pb, 1);
            SDL_DrawGPUPrimitives(rp, 6, 1, under + Uint32(i) * 6, 0);
        }
        SDL_BindGPUGraphicsPipeline(rp, t.pipe);
        SDL_BindGPUFragmentSamplers(rp, 0, &tsb, 1);
    }
    if (Uint32(v.size()) > texts) SDL_DrawGPUPrimitives(rp, Uint32(v.size()) - texts, 1, texts, 0);
    SDL_EndGPURenderPass(rp);
}

void load_picture_gpu(SDL_GPUDevice* dev, OverlayGpu& t, const std::vector<unsigned char>& frag, const std::string& folder) {
    SDL_GPUShaderCreateInfo si{};
    si.entrypoint = "main", si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    si.code = frag.data(), si.code_size = frag.size(), si.stage = SDL_GPU_SHADERSTAGE_FRAGMENT, si.num_samplers = 1;
    if (t.picture_fs) SDL_ReleaseGPUShader(dev, t.picture_fs);
    t.picture_fs = SDL_CreateGPUShader(dev, &si);
    require(t.picture_fs, "shader das imagens da tela");
    t.picture_folder = folder;
    if (t.pipe) SDL_ReleaseGPUGraphicsPipeline(dev, t.pipe), t.pipe = nullptr;  // made again with both
}

void release_overlay_gpu(SDL_GPUDevice* dev, OverlayGpu& t) {
    for (SDL_GPUGraphicsPipeline* p : {t.pipe, t.picture_pipe})
        if (p) SDL_ReleaseGPUGraphicsPipeline(dev, p);
    for (auto& [file, tex] : t.pictures)
        if (tex) SDL_ReleaseGPUTexture(dev, tex);
    if (t.picture_fs) SDL_ReleaseGPUShader(dev, t.picture_fs);
    if (t.vb) SDL_ReleaseGPUBuffer(dev, t.vb);
    if (t.atlas) SDL_ReleaseGPUTexture(dev, t.atlas);
    if (t.sampler) SDL_ReleaseGPUSampler(dev, t.sampler);
    for (SDL_GPUShader* s : {t.vs, t.fs})
        if (s) SDL_ReleaseGPUShader(dev, s);
    t = OverlayGpu{};
}
