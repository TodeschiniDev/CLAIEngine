#include "video.h"
#include <SDL3/SDL.h>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>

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
    float cor[4];
};

// Uniformes do fragmento (std140: so vec4). Ver shaders/cena.frag.
struct UniformesLuz {
    float ceu[4], geral[4], nevoa[4], info[4], olho[4];
    float pontos[16][4];
    float farol[3][4];
};

UniformesLuz preparar_luz(const Iluminacao& l, const float olho[3]) {
    UniformesLuz u{};
    for (int i = 0; i < 3; i++) u.ceu[i] = l.ceu[i], u.nevoa[i] = l.nevoa[i], u.olho[i] = olho[i];
    u.geral[0] = l.luz_geral, u.geral[1] = l.sol, u.geral[2] = l.nevoa_inicio, u.geral[3] = l.nevoa_fim;
    u.info[0] = float(l.n_pontos), u.info[1] = l.tem_farol ? 1.0f : 0.0f;
    for (int k = 0; k < l.n_pontos && k < 8; k++) {
        const Iluminacao::Ponto& q = l.pontos[k];
        for (int i = 0; i < 3; i++) u.pontos[2 * k][i] = q.pos[i], u.pontos[2 * k + 1][i] = q.cor[i];
        u.pontos[2 * k][3] = q.alcance, u.pontos[2 * k + 1][3] = q.intensidade;
    }
    for (int i = 0; i < 3; i++) u.farol[0][i] = l.farol_pos[i], u.farol[1][i] = l.farol_dir[i], u.farol[2][i] = l.farol_cor[i];
    u.farol[0][3] = l.farol_alcance, u.farol[1][3] = l.farol_cos, u.farol[2][3] = l.farol_intensidade;
    return u;
}

struct MalhaGpu {
    SDL_GPUBuffer *vb = nullptr, *ib = nullptr;
    Uint32 n_indices = 0;
};

}  // namespace

struct Video::Dados {
    SDL_GPUDevice* dev = nullptr;
    SDL_Window* janela = nullptr;
    SDL_GPUShader *vs = nullptr, *fs = nullptr;
    SDL_GPUGraphicsPipeline* pipe = nullptr;
    SDL_GPUTextureFormat formato_pipe = SDL_GPU_TEXTUREFORMAT_INVALID;
    std::vector<MalhaGpu> malhas;
    SDL_GPUTexture* prof = nullptr;
    Uint32 prof_l = 0, prof_a = 0;
    SDL_Gamepad* controle = nullptr;

    void pipeline(SDL_GPUTextureFormat formato) {
        if (pipe && formato == formato_pipe) return;
        if (pipe) SDL_ReleaseGPUGraphicsPipeline(dev, pipe);
        SDL_GPUVertexBufferDescription vbd{0, sizeof(Vertice), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
        SDL_GPUVertexAttribute atr[2] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 0},
                                         {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 12}};
        SDL_GPUColorTargetDescription cor{};
        cor.format = formato;
        SDL_GPUGraphicsPipelineCreateInfo pi{};
        pi.vertex_shader = vs, pi.fragment_shader = fs;
        pi.vertex_input_state = {&vbd, 1, atr, 2};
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
        ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
        ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        ti.width = l, ti.height = a, ti.layer_count_or_depth = 1, ti.num_levels = 1;
        prof = SDL_CreateGPUTexture(dev, &ti);
        exigir(prof, "textura de profundidade");
        prof_l = l, prof_a = a;
    }

    void desenhar(SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* alvo, SDL_GPUTextureFormat formato, Uint32 l, Uint32 a,
                  const Vista& v, const std::vector<Desenho>& cena, const Iluminacao& luz) {
        if (!vs) throw std::runtime_error("faltam os shaders antes de desenhar");
        pipeline(formato);
        profundidade(l, a);
        float olho[3];
        v.olho(olho);
        Mat4 vp = Mat4::perspectiva(0.8f, float(l) / float(a), 0.1f, 300.0f) * Mat4::olhar_para(olho, v.alvo);
        SDL_GPUColorTargetInfo ct{};
        ct.texture = alvo, ct.clear_color = {luz.ceu[0], luz.ceu[1], luz.ceu[2], 1};
        ct.load_op = SDL_GPU_LOADOP_CLEAR, ct.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPUDepthStencilTargetInfo pt{};
        pt.texture = prof, pt.clear_depth = 1;
        pt.load_op = SDL_GPU_LOADOP_CLEAR, pt.store_op = SDL_GPU_STOREOP_DONT_CARE;
        SDL_GPURenderPass* rp = SDL_BeginGPURenderPass(cmd, &ct, 1, &pt);
        SDL_BindGPUGraphicsPipeline(rp, pipe);
        UniformesLuz ul = preparar_luz(luz, olho);
        SDL_PushGPUFragmentUniformData(cmd, 0, &ul, sizeof ul);
        for (const Desenho& d : cena) {
            if (d.malha < 0 || d.malha >= int(malhas.size())) continue;
            const MalhaGpu& mg = malhas[size_t(d.malha)];
            Uniformes u{vp * d.modelo, d.modelo, {d.cor[0], d.cor[1], d.cor[2], 1}};
            SDL_GPUBufferBinding bv{mg.vb, 0}, bi{mg.ib, 0};
            SDL_BindGPUVertexBuffers(rp, 0, &bv, 1);
            SDL_BindGPUIndexBuffer(rp, &bi, SDL_GPU_INDEXELEMENTSIZE_32BIT);
            SDL_PushGPUVertexUniformData(cmd, 0, &u, sizeof u);
            SDL_DrawGPUIndexedPrimitives(rp, mg.n_indices, 1, 0, 0, 0);
        }
        SDL_EndGPURenderPass(rp);
    }
};

Video::Video(Modo modo) : d(std::make_unique<Dados>()) {
    if (modo == Modo::teste) {
        definir_ambiente("VK_DRIVER_FILES", CLAI_LAVAPIPE);  // placa simulada, nunca a de verdade
        definir_ambiente("VK_ICD_FILENAMES", CLAI_LAVAPIPE);  // mesmo pedido, para carregadores antigos
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
        SDL_SetLogPriorities(SDL_LOG_PRIORITY_ERROR);
    }
    exigir(SDL_Init(modo == Modo::teste ? SDL_INIT_VIDEO : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD), "SDL_Init");
    d->dev = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, "vulkan");
    exigir(d->dev, "dispositivo de video Vulkan");
    if (modo == Modo::teste && placa().find("llvmpipe") == std::string::npos)
        throw std::runtime_error("foto de teste exige a placa simulada (lavapipe), mas veio '" + placa() + "'");
}

Video::~Video() {
    if (d->dev) {
        SDL_WaitForGPUIdle(d->dev);
        for (MalhaGpu& m : d->malhas) SDL_ReleaseGPUBuffer(d->dev, m.vb), SDL_ReleaseGPUBuffer(d->dev, m.ib);
        if (d->prof) SDL_ReleaseGPUTexture(d->dev, d->prof);
        if (d->pipe) SDL_ReleaseGPUGraphicsPipeline(d->dev, d->pipe);
        for (SDL_GPUShader* s : {d->vs, d->fs})
            if (s) SDL_ReleaseGPUShader(d->dev, s);
        if (d->janela) SDL_ReleaseWindowFromGPUDevice(d->dev, d->janela);
        SDL_DestroyGPUDevice(d->dev);
    }
    if (d->janela) SDL_DestroyWindow(d->janela);
    if (d->controle) SDL_CloseGamepad(d->controle);
    SDL_Quit();
}

std::string Video::placa() const {
    return SDL_GetStringProperty(SDL_GetGPUDeviceProperties(d->dev), SDL_PROP_GPU_DEVICE_NAME_STRING, "?");
}

void Video::carregar_shaders(const std::string& vert_spv, const std::string& frag_spv) {
    auto v = ler(vert_spv), f = ler(frag_spv);
    SDL_GPUShaderCreateInfo si{};
    si.entrypoint = "main", si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    si.code = v.data(), si.code_size = v.size(), si.stage = SDL_GPU_SHADERSTAGE_VERTEX, si.num_uniform_buffers = 1;
    SDL_GPUShader* vs = SDL_CreateGPUShader(d->dev, &si);
    si.code = f.data(), si.code_size = f.size(), si.stage = SDL_GPU_SHADERSTAGE_FRAGMENT, si.num_uniform_buffers = 1;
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
    d->pipe = nullptr;
}

int Video::enviar(const Malha& m) {
    MalhaGpu mg;
    Uint32 tv = Uint32(m.vertices.size() * sizeof(Vertice)), tidx = Uint32(m.indices.size() * 4);
    SDL_GPUBufferCreateInfo bi{SDL_GPU_BUFFERUSAGE_VERTEX, tv, 0};
    mg.vb = SDL_CreateGPUBuffer(d->dev, &bi);
    bi.usage = SDL_GPU_BUFFERUSAGE_INDEX, bi.size = tidx;
    mg.ib = SDL_CreateGPUBuffer(d->dev, &bi);
    exigir(mg.vb && mg.ib, "memoria da malha");
    SDL_GPUTransferBufferCreateInfo ti{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, tv + tidx, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(d->dev, &ti);
    auto* p = static_cast<Uint8*>(SDL_MapGPUTransferBuffer(d->dev, tb, false));
    std::memcpy(p, m.vertices.data(), tv);
    std::memcpy(p + tv, m.indices.data(), tidx);
    SDL_UnmapGPUTransferBuffer(d->dev, tb);
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(d->dev);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation de{tb, 0};
    SDL_GPUBufferRegion para{mg.vb, 0, tv};
    SDL_UploadToGPUBuffer(cp, &de, &para, false);
    de.offset = tv, para = {mg.ib, 0, tidx};
    SDL_UploadToGPUBuffer(cp, &de, &para, false);
    SDL_EndGPUCopyPass(cp);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_WaitForGPUIdle(d->dev);
    SDL_ReleaseGPUTransferBuffer(d->dev, tb);
    mg.n_indices = Uint32(m.indices.size());
    d->malhas.push_back(mg);
    return int(d->malhas.size() - 1);
}

Imagem Video::foto(int largura, int altura, const Vista& v, const std::vector<Desenho>& cena, const Iluminacao& luz) {
    const auto formato = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = formato, ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    ti.width = Uint32(largura), ti.height = Uint32(altura), ti.layer_count_or_depth = 1, ti.num_levels = 1;
    SDL_GPUTexture* alvo = SDL_CreateGPUTexture(d->dev, &ti);
    SDL_GPUTransferBufferCreateInfo bi{SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, Uint32(largura * altura * 4), 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(d->dev, &bi);
    exigir(alvo && tb, "textura da foto");
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(d->dev);
    d->desenhar(cmd, alvo, formato, ti.width, ti.height, v, cena, luz);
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

void Video::quadro(const Vista& v, const std::vector<Desenho>& cena, const Iluminacao& luz) {
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(d->dev);
    SDL_GPUTexture* tela = nullptr;
    Uint32 l = 0, a = 0;
    exigir(SDL_WaitAndAcquireGPUSwapchainTexture(cmd, d->janela, &tela, &l, &a), "imagem da janela");
    if (tela) d->desenhar(cmd, tela, SDL_GetGPUSwapchainTextureFormat(d->dev, d->janela), l, a, v, cena, luz);
    SDL_SubmitGPUCommandBuffer(cmd);
}

Controles Video::controles() {
    Controles c;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_QUIT) c.fechar = true;
        if (e.type == SDL_EVENT_MOUSE_WHEEL) c.roda += e.wheel.y;
        if (e.type == SDL_EVENT_GAMEPAD_ADDED && !d->controle) d->controle = SDL_OpenGamepad(e.gdevice.which);
        if (e.type == SDL_EVENT_GAMEPAD_REMOVED && d->controle && SDL_GetGamepadID(d->controle) == e.gdevice.which)
            SDL_CloseGamepad(d->controle), d->controle = nullptr;
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH) c.jogador[1].pular = true;
        if (e.type != SDL_EVENT_KEY_DOWN || e.key.repeat) continue;
        switch (e.key.key) {
            case SDLK_ESCAPE: c.fechar = true; break;
            case SDLK_SPACE: c.jogador[0].pular = true; break;
            case SDLK_RETURN: c.jogador[1].pular = true; break;
            case SDLK_P: c.pausar = true; break;
            case SDLK_R: c.recomecar = true; break;
            case SDLK_F12: c.foto = true; break;
            default: break;
        }
    }
    const bool* t = SDL_GetKeyboardState(nullptr);
    ControleJogador& j1 = c.jogador[0];
    j1.frente = t[SDL_SCANCODE_W], j1.tras = t[SDL_SCANCODE_S], j1.esquerda = t[SDL_SCANCODE_A], j1.direita = t[SDL_SCANCODE_D];
    ControleJogador& j2 = c.jogador[1];
    c.controle_ligado = d->controle != nullptr;
    if (d->controle) {
        const Sint16 zona_morta = 11000;  // alavanca quase no centro conta como parada
        Sint16 x = SDL_GetGamepadAxis(d->controle, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(d->controle, SDL_GAMEPAD_AXIS_LEFTY);
        j2.esquerda = x < -zona_morta, j2.direita = x > zona_morta, j2.frente = y < -zona_morta, j2.tras = y > zona_morta;
    } else {
        j2.frente = t[SDL_SCANCODE_UP], j2.tras = t[SDL_SCANCODE_DOWN], j2.esquerda = t[SDL_SCANCODE_LEFT], j2.direita = t[SDL_SCANCODE_RIGHT];
    }
    c.girar_esq = t[SDL_SCANCODE_Q], c.girar_dir = t[SDL_SCANCODE_E];
    return c;
}
