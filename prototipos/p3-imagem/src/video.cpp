#include "video.h"
#include <SDL3/SDL.h>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

namespace {

void definir_ambiente(const char* nome, std::string valor) {
#ifdef _WIN32
    for (char& c : valor)
        if (c == '/') c = '\\';  // o carregador do Vulkan no Windows nao aceita '/' no caminho
    _putenv_s(nome, valor.c_str());
#else
    setenv(nome, valor.c_str(), 1);
#endif
}

std::vector<Uint8> ler(const std::string& caminho) {
    std::ifstream f(caminho, std::ios::binary);
    if (!f) throw std::runtime_error("shader nao encontrado: " + caminho);
    return {std::istreambuf_iterator<char>(f), {}};
}

void exigir(bool ok, const char* o_que) {
    if (!ok) throw std::runtime_error(std::string(o_que) + ": " + SDL_GetError());
}

struct Uniformes {
    Mat4 mvp, modelo;
};

}  // namespace

struct Video::Dados {
    Modo modo;
    SDL_GPUDevice* dev = nullptr;
    SDL_Window* janela = nullptr;
    SDL_GPUShader *vs = nullptr, *fs = nullptr;
    SDL_GPUGraphicsPipeline* pipe = nullptr;
    SDL_GPUTextureFormat formato_pipe = SDL_GPU_TEXTUREFORMAT_INVALID;
    SDL_GPUBuffer *vb = nullptr, *ib = nullptr;
    Uint32 n_indices = 0;
    SDL_GPUTexture* prof = nullptr;
    Uint32 prof_l = 0, prof_a = 0;
    bool foto_pedida = false;

    void pipeline(SDL_GPUTextureFormat formato) {
        if (pipe && formato == formato_pipe) return;
        if (pipe) SDL_ReleaseGPUGraphicsPipeline(dev, pipe);
        SDL_GPUVertexBufferDescription vbd{0, sizeof(Vertice), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
        SDL_GPUVertexAttribute atr[3] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 0},
                                         {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 12},
                                         {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 24}};
        SDL_GPUColorTargetDescription cor{};
        cor.format = formato;
        SDL_GPUGraphicsPipelineCreateInfo pi{};
        pi.vertex_shader = vs;
        pi.fragment_shader = fs;
        pi.vertex_input_state = {&vbd, 1, atr, 3};
        pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
        pi.depth_stencil_state.enable_depth_test = true;
        pi.depth_stencil_state.enable_depth_write = true;
        pi.target_info.color_target_descriptions = &cor;
        pi.target_info.num_color_targets = 1;
        pi.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
        pi.target_info.has_depth_stencil_target = true;
        pipe = SDL_CreateGPUGraphicsPipeline(dev, &pi);
        exigir(pipe, "pipeline");
        formato_pipe = formato;
    }

    void profundidade(Uint32 l, Uint32 a) {
        if (prof && l == prof_l && a == prof_a) return;
        if (prof) SDL_ReleaseGPUTexture(dev, prof);
        SDL_GPUTextureCreateInfo ti{};
        ti.type = SDL_GPU_TEXTURETYPE_2D;
        ti.format = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
        ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        ti.width = l, ti.height = a, ti.layer_count_or_depth = 1, ti.num_levels = 1;
        prof = SDL_CreateGPUTexture(dev, &ti);
        exigir(prof, "textura de profundidade");
        prof_l = l, prof_a = a;
    }

    void desenhar(SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* alvo, SDL_GPUTextureFormat formato, Uint32 l, Uint32 a,
                  const Camera& c) {
        if (!vs || !vb) throw std::runtime_error("faltam shaders ou malha antes de desenhar");
        pipeline(formato);
        profundidade(l, a);
        Uniformes u;
        u.modelo = Mat4::giro_y(c.giro);
        u.mvp = Mat4::perspectiva(0.8f, float(l) / float(a), 0.1f, 50.0f) * Mat4::olhar_para(c.olho, c.alvo) * u.modelo;
        SDL_GPUColorTargetInfo ct{};
        ct.texture = alvo;
        ct.clear_color = {0.55f, 0.7f, 0.85f, 1};
        ct.load_op = SDL_GPU_LOADOP_CLEAR;
        ct.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPUDepthStencilTargetInfo pt{};
        pt.texture = prof;
        pt.clear_depth = 1;
        pt.load_op = SDL_GPU_LOADOP_CLEAR;
        pt.store_op = SDL_GPU_STOREOP_DONT_CARE;
        SDL_GPURenderPass* rp = SDL_BeginGPURenderPass(cmd, &ct, 1, &pt);
        SDL_BindGPUGraphicsPipeline(rp, pipe);
        SDL_GPUBufferBinding bv{vb, 0}, bi{ib, 0};
        SDL_BindGPUVertexBuffers(rp, 0, &bv, 1);
        SDL_BindGPUIndexBuffer(rp, &bi, SDL_GPU_INDEXELEMENTSIZE_32BIT);
        SDL_PushGPUVertexUniformData(cmd, 0, &u, sizeof u);
        SDL_DrawGPUIndexedPrimitives(rp, n_indices, 1, 0, 0, 0);
        SDL_EndGPURenderPass(rp);
    }
};

Video::Video(Modo modo) : d(std::make_unique<Dados>()) {
    d->modo = modo;
    if (modo == Modo::teste) {
        definir_ambiente("VK_DRIVER_FILES", CLAI_LAVAPIPE);  // placa simulada, nunca a de verdade
        definir_ambiente("VK_ICD_FILENAMES", CLAI_LAVAPIPE);  // mesmo pedido, para carregadores antigos
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
        SDL_SetLogPriorities(SDL_LOG_PRIORITY_ERROR);
    }
    exigir(SDL_Init(SDL_INIT_VIDEO), "SDL_Init");
    d->dev = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, "vulkan");
    exigir(d->dev, "dispositivo de video Vulkan");
    if (modo == Modo::teste && placa().find("llvmpipe") == std::string::npos)
        throw std::runtime_error("foto de teste exige a placa simulada (lavapipe), mas veio '" + placa() +
                                 "'. Confira " CLAI_LAVAPIPE);
}

Video::~Video() {
    if (d->dev) {
        SDL_WaitForGPUIdle(d->dev);
        for (SDL_GPUBuffer* b : {d->vb, d->ib})
            if (b) SDL_ReleaseGPUBuffer(d->dev, b);
        if (d->prof) SDL_ReleaseGPUTexture(d->dev, d->prof);
        if (d->pipe) SDL_ReleaseGPUGraphicsPipeline(d->dev, d->pipe);
        for (SDL_GPUShader* s : {d->vs, d->fs})
            if (s) SDL_ReleaseGPUShader(d->dev, s);
        if (d->janela) SDL_ReleaseWindowFromGPUDevice(d->dev, d->janela);
        SDL_DestroyGPUDevice(d->dev);
    }
    if (d->janela) SDL_DestroyWindow(d->janela);
    SDL_Quit();
}

std::string Video::placa() const {
    return SDL_GetStringProperty(SDL_GetGPUDeviceProperties(d->dev), SDL_PROP_GPU_DEVICE_NAME_STRING, "?");
}

void Video::carregar_shaders(const std::string& vert_spv, const std::string& frag_spv) {
    auto v = ler(vert_spv), f = ler(frag_spv);
    SDL_GPUShaderCreateInfo si{};
    si.entrypoint = "main";
    si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    si.code = v.data(), si.code_size = v.size(), si.stage = SDL_GPU_SHADERSTAGE_VERTEX, si.num_uniform_buffers = 1;
    SDL_GPUShader* vs = SDL_CreateGPUShader(d->dev, &si);
    si.code = f.data(), si.code_size = f.size(), si.stage = SDL_GPU_SHADERSTAGE_FRAGMENT, si.num_uniform_buffers = 0;
    SDL_GPUShader* fs = SDL_CreateGPUShader(d->dev, &si);
    if (!vs || !fs) {
        std::string erro = SDL_GetError();
        if (vs) SDL_ReleaseGPUShader(d->dev, vs);
        if (fs) SDL_ReleaseGPUShader(d->dev, fs);
        throw std::runtime_error("shader recusado: " + erro);
    }
    SDL_WaitForGPUIdle(d->dev);
    for (SDL_GPUShader* s : {d->vs, d->fs})
        if (s) SDL_ReleaseGPUShader(d->dev, s);
    d->vs = vs, d->fs = fs;
    if (d->pipe) SDL_ReleaseGPUGraphicsPipeline(d->dev, d->pipe);
    d->pipe = nullptr;  // refeito no proximo desenho
}

void Video::enviar(const Malha& m) {
    SDL_WaitForGPUIdle(d->dev);
    for (SDL_GPUBuffer* b : {d->vb, d->ib})
        if (b) SDL_ReleaseGPUBuffer(d->dev, b);
    Uint32 tv = Uint32(m.vertices.size() * sizeof(Vertice)), tidx = Uint32(m.indices.size() * 4);
    SDL_GPUBufferCreateInfo bi{SDL_GPU_BUFFERUSAGE_VERTEX, tv, 0};
    d->vb = SDL_CreateGPUBuffer(d->dev, &bi);
    bi.usage = SDL_GPU_BUFFERUSAGE_INDEX, bi.size = tidx;
    d->ib = SDL_CreateGPUBuffer(d->dev, &bi);
    exigir(d->vb && d->ib, "memoria da malha");
    SDL_GPUTransferBufferCreateInfo ti{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, tv + tidx, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(d->dev, &ti);
    auto* p = static_cast<Uint8*>(SDL_MapGPUTransferBuffer(d->dev, tb, false));
    std::memcpy(p, m.vertices.data(), tv);
    std::memcpy(p + tv, m.indices.data(), tidx);
    SDL_UnmapGPUTransferBuffer(d->dev, tb);
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(d->dev);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation de{tb, 0};
    SDL_GPUBufferRegion para{d->vb, 0, tv};
    SDL_UploadToGPUBuffer(cp, &de, &para, false);
    de.offset = tv, para = {d->ib, 0, tidx};
    SDL_UploadToGPUBuffer(cp, &de, &para, false);
    SDL_EndGPUCopyPass(cp);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_WaitForGPUIdle(d->dev);
    SDL_ReleaseGPUTransferBuffer(d->dev, tb);
    d->n_indices = Uint32(m.indices.size());
}

Imagem Video::foto(int largura, int altura, const Camera& c) {
    const auto formato = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = formato, ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    ti.width = Uint32(largura), ti.height = Uint32(altura), ti.layer_count_or_depth = 1, ti.num_levels = 1;
    SDL_GPUTexture* alvo = SDL_CreateGPUTexture(d->dev, &ti);
    SDL_GPUTransferBufferCreateInfo bi{SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, Uint32(largura * altura * 4), 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(d->dev, &bi);
    exigir(alvo && tb, "textura da foto");
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(d->dev);
    d->desenhar(cmd, alvo, formato, ti.width, ti.height, c);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureRegion reg{};
    reg.texture = alvo, reg.w = ti.width, reg.h = ti.height, reg.d = 1;
    SDL_GPUTextureTransferInfo tt{};
    tt.transfer_buffer = tb;
    SDL_DownloadFromGPUTexture(cp, &reg, &tt);
    SDL_EndGPUCopyPass(cp);
    SDL_GPUFence* cerca = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
    SDL_WaitForGPUFences(d->dev, true, &cerca, 1);
    SDL_ReleaseGPUFence(d->dev, cerca);
    Imagem img;
    img.largura = largura, img.altura = altura;
    auto* px = static_cast<Uint8*>(SDL_MapGPUTransferBuffer(d->dev, tb, false));
    img.rgba.assign(px, px + size_t(largura) * altura * 4);
    SDL_UnmapGPUTransferBuffer(d->dev, tb);
    SDL_ReleaseGPUTransferBuffer(d->dev, tb);
    SDL_ReleaseGPUTexture(d->dev, alvo);
    return img;
}

void Video::abrir_janela(int largura, int altura, const std::string& titulo) {
    d->janela = SDL_CreateWindow(titulo.c_str(), largura, altura, SDL_WINDOW_RESIZABLE);
    exigir(d->janela, "janela");
    exigir(SDL_ClaimWindowForGPUDevice(d->dev, d->janela), "ligar janela ao video");
}

bool Video::quadro(const Camera& c) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_QUIT) return false;
        if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_F12) d->foto_pedida = true;
        if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE) return false;
    }
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(d->dev);
    SDL_GPUTexture* tela = nullptr;
    Uint32 l = 0, a = 0;
    exigir(SDL_WaitAndAcquireGPUSwapchainTexture(cmd, d->janela, &tela, &l, &a), "imagem da janela");
    if (tela) d->desenhar(cmd, tela, SDL_GetGPUSwapchainTextureFormat(d->dev, d->janela), l, a, c);
    SDL_SubmitGPUCommandBuffer(cmd);
    return true;
}

bool Video::tecla_foto() {
    bool r = d->foto_pedida;
    d->foto_pedida = false;
    return r;
}
