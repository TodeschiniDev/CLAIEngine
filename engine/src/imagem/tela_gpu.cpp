// Texto e barras por cima da cena: segundo passo de desenho, 2D, com transparencia, letras vindas do atlas.
#include "video_interno.h"
#include <cstring>

void carregar_tela_gpu(SDL_GPUDevice* dev, TelaGpu& t, const std::vector<unsigned char>& vert,
                       const std::vector<unsigned char>& frag, const Fonte& fonte) {
    liberar_tela_gpu(dev, t);
    SDL_GPUShaderCreateInfo si{};
    si.entrypoint = "main", si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    si.code = vert.data(), si.code_size = vert.size(), si.stage = SDL_GPU_SHADERSTAGE_VERTEX, si.num_uniform_buffers = 1;
    t.vs = SDL_CreateGPUShader(dev, &si);
    si.code = frag.data(), si.code_size = frag.size(), si.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    si.num_uniform_buffers = 0, si.num_samplers = 1;
    t.fs = SDL_CreateGPUShader(dev, &si);
    exigir(t.vs && t.fs, "shaders da tela");

    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = SDL_GPU_TEXTUREFORMAT_R8_UNORM, ti.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    ti.width = ti.height = Fonte::LADO, ti.layer_count_or_depth = 1, ti.num_levels = 1;
    t.atlas = SDL_CreateGPUTexture(dev, &ti);
    SDL_GPUSamplerCreateInfo ai{};
    ai.min_filter = ai.mag_filter = SDL_GPU_FILTER_LINEAR;
    ai.address_mode_u = ai.address_mode_v = ai.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    t.amostra = SDL_CreateGPUSampler(dev, &ai);
    exigir(t.atlas && t.amostra, "atlas da fonte");

    const Uint32 tam = Uint32(fonte.imagem().size());
    SDL_GPUTransferBufferCreateInfo bi{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, tam, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev, &bi);
    std::memcpy(SDL_MapGPUTransferBuffer(dev, tb, false), fonte.imagem().data(), tam);
    SDL_UnmapGPUTransferBuffer(dev, tb);
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureTransferInfo de{};
    de.transfer_buffer = tb;
    SDL_GPUTextureRegion para{};
    para.texture = t.atlas, para.w = para.h = Fonte::LADO, para.d = 1;
    SDL_UploadToGPUTexture(cp, &de, &para, false);
    SDL_EndGPUCopyPass(cp);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_WaitForGPUIdle(dev);
    SDL_ReleaseGPUTransferBuffer(dev, tb);
}

namespace {

void pipeline(SDL_GPUDevice* dev, TelaGpu& t, SDL_GPUTextureFormat formato) {
    if (t.pipe && formato == t.formato_pipe) return;
    if (t.pipe) SDL_ReleaseGPUGraphicsPipeline(dev, t.pipe);
    SDL_GPUVertexBufferDescription vbd{0, sizeof(Fonte::Vertice), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
    SDL_GPUVertexAttribute atr[3] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, 0},
                                     {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, 8},
                                     {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 16}};
    SDL_GPUColorTargetDescription cor{};
    cor.format = formato;
    SDL_GPUColorTargetBlendState& m = cor.blend_state;
    m.enable_blend = true;
    m.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA, m.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    m.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE, m.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    m.color_blend_op = m.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    SDL_GPUGraphicsPipelineCreateInfo pi{};
    pi.vertex_shader = t.vs, pi.fragment_shader = t.fs;
    pi.vertex_input_state = {&vbd, 1, atr, 3};
    pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pi.target_info.color_target_descriptions = &cor;
    pi.target_info.num_color_targets = 1;
    t.pipe = SDL_CreateGPUGraphicsPipeline(dev, &pi);
    exigir(t.pipe, "pipeline da tela");
    t.formato_pipe = formato;
}

}  // namespace

void desenhar_tela(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, TelaGpu& t, SDL_GPUTexture* alvo,
                   SDL_GPUTextureFormat formato, Uint32 l, Uint32 a, const Tela& tela, const Fonte& fonte) {
    std::vector<Fonte::Vertice> v;
    for (const Tela::Retangulo& r : tela.retangulos) Fonte::retangulo(v, r.x, r.y, r.l, r.a, r.cor);
    for (const Tela::Texto& x : tela.textos) fonte.escrever(v, x.texto, x.x, x.y, x.tamanho, x.cor);
    if (v.empty()) return;
    pipeline(dev, t, formato);
    const Uint32 tam = Uint32(v.size() * sizeof(Fonte::Vertice));
    if (tam > t.vb_tamanho) {
        if (t.vb) SDL_ReleaseGPUBuffer(dev, t.vb);
        SDL_GPUBufferCreateInfo bi{SDL_GPU_BUFFERUSAGE_VERTEX, tam, 0};
        t.vb = SDL_CreateGPUBuffer(dev, &bi);
        exigir(t.vb, "memoria da tela");
        t.vb_tamanho = tam;
    }
    SDL_GPUTransferBufferCreateInfo ti{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, tam, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev, &ti);
    std::memcpy(SDL_MapGPUTransferBuffer(dev, tb, false), v.data(), tam);
    SDL_UnmapGPUTransferBuffer(dev, tb);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation de{tb, 0};
    SDL_GPUBufferRegion para{t.vb, 0, tam};
    SDL_UploadToGPUBuffer(cp, &de, &para, true);
    SDL_EndGPUCopyPass(cp);
    SDL_ReleaseGPUTransferBuffer(dev, tb);  // o SDL so solta depois que a placa usar

    SDL_GPUColorTargetInfo ct{};
    ct.texture = alvo, ct.load_op = SDL_GPU_LOADOP_LOAD, ct.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* rp = SDL_BeginGPURenderPass(cmd, &ct, 1, nullptr);
    SDL_BindGPUGraphicsPipeline(rp, t.pipe);
    const float tamanho[2] = {float(l), float(a)};
    SDL_PushGPUVertexUniformData(cmd, 0, tamanho, sizeof tamanho);
    SDL_GPUTextureSamplerBinding tsb{t.atlas, t.amostra};
    SDL_BindGPUFragmentSamplers(rp, 0, &tsb, 1);
    SDL_GPUBufferBinding bv{t.vb, 0};
    SDL_BindGPUVertexBuffers(rp, 0, &bv, 1);
    SDL_DrawGPUPrimitives(rp, Uint32(v.size()), 1, 0, 0);
    SDL_EndGPURenderPass(rp);
}

void liberar_tela_gpu(SDL_GPUDevice* dev, TelaGpu& t) {
    if (t.pipe) SDL_ReleaseGPUGraphicsPipeline(dev, t.pipe);
    if (t.vb) SDL_ReleaseGPUBuffer(dev, t.vb);
    if (t.atlas) SDL_ReleaseGPUTexture(dev, t.atlas);
    if (t.amostra) SDL_ReleaseGPUSampler(dev, t.amostra);
    for (SDL_GPUShader* s : {t.vs, t.fs})
        if (s) SDL_ReleaseGPUShader(dev, s);
    t = TelaGpu{};
}
