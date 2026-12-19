#include "video.h"
#include "video_internal.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace {

void set_env(const char* name, std::string value) {
#ifdef _WIN32
    for (char& c : value)
        if (c == '/') c = '\\';  // the Vulkan loader on Windows rejects '/' in paths
    _putenv_s(name, value.c_str());
#else
    setenv(name, value.c_str(), 1);
#endif
}

std::vector<Uint8> read_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("shader nao encontrado: " + path);
    return {std::istreambuf_iterator<char>(f), {}};
}

}  // namespace

Video::Video(Mode mode) : d(std::make_unique<Impl>()) {
    if (mode == Mode::test) {
        set_env("VK_DRIVER_FILES", CLAI_LAVAPIPE);  // placa simulada, nunca a de verdade
        set_env("VK_ICD_FILENAMES", CLAI_LAVAPIPE);  // mesmo pedido, para carregadores antigos
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
        SDL_SetLogPriorities(SDL_LOG_PRIORITY_ERROR);
    }
    require(SDL_Init(mode == Mode::test ? SDL_INIT_VIDEO : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD), "SDL_Init");
    d->dev = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, "vulkan");
    require(d->dev, "dispositivo de video Vulkan");
    if (mode == Mode::test && gpu_name().find("llvmpipe") == std::string::npos)
        throw std::runtime_error("foto de teste exige a placa simulada (lavapipe), mas veio '" + gpu_name() + "'");
}

Video::~Video() {
    if (d->dev) {
        SDL_WaitForGPUIdle(d->dev);
        for (GpuMesh& m : d->meshes)
            if (m.vb) SDL_ReleaseGPUBuffer(d->dev, m.vb), SDL_ReleaseGPUBuffer(d->dev, m.ib);
        release_scene_gpu(d->dev, d->scene_gpu);
        release_skinned_gpu(d->dev, d->skinned_gpu);
        release_shadow_gpu(d->dev, d->shadow);
        if (d->depth) SDL_ReleaseGPUTexture(d->dev, d->depth);
        if (d->pipe) SDL_ReleaseGPUGraphicsPipeline(d->dev, d->pipe);
        release_overlay_gpu(d->dev, d->overlay_gpu);
        release_veil_gpu(d->dev, d->veil_gpu);
        release_ghost_gpu(d->dev, d->ghost), release_ghost_gpu(d->dev, d->glass);
        release_post_gpu(d->dev, d->post);
        for (SDL_GPUShader* s : {d->vs, d->fs})
            if (s) SDL_ReleaseGPUShader(d->dev, s);
        if (d->window) SDL_ReleaseWindowFromGPUDevice(d->dev, d->window);
        SDL_DestroyGPUDevice(d->dev);
    }
    if (d->window) SDL_DestroyWindow(d->window);
    SDL_Quit();
}

std::string Video::gpu_name() const {
    return SDL_GetStringProperty(SDL_GetGPUDeviceProperties(d->dev), SDL_PROP_GPU_DEVICE_NAME_STRING, "?");
}

void Video::load_shaders(const std::string& vert_spv, const std::string& frag_spv) {
    auto v = read_file(vert_spv), f = read_file(frag_spv);
    SDL_GPUShaderCreateInfo si{};
    si.entrypoint = "main", si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    si.code = v.data(), si.code_size = v.size(), si.stage = SDL_GPU_SHADERSTAGE_VERTEX, si.num_uniform_buffers = 1;
    SDL_GPUShader* vs = SDL_CreateGPUShader(d->dev, &si);
    si.code = f.data(), si.code_size = f.size(), si.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    si.num_uniform_buffers = 2;  // the light; the mesh's material (has a relief map)
    si.num_samplers = 4;         // the mesh's texture, the sun's shadow map, the mesh's relief, its shine
    SDL_GPUShader* fs = SDL_CreateGPUShader(d->dev, &si);
    if (!vs || !fs) {
        std::string error = SDL_GetError();
        if (vs) SDL_ReleaseGPUShader(d->dev, vs);
        if (fs) SDL_ReleaseGPUShader(d->dev, fs);
        throw std::runtime_error("shader recusado: " + error);
    }
    SDL_WaitForGPUIdle(d->dev);
    for (SDL_GPUShader* s : {d->vs, d->fs})
        if (s) SDL_ReleaseGPUShader(d->dev, s);
    d->vs = vs, d->fs = fs;
    ensure_texture_basics(d->dev, d->skinned_gpu);
    // The sun's shadow shader lives next to the scene's (shadow.frag.spv); without it, no shadows.
    const std::string folder = frag_spv.substr(0, frag_spv.find_last_of("/\\") + 1);
    if (std::ifstream(folder + "shadow.frag.spv")) load_shadow_shader(d->dev, d->shadow, read_file(folder + "shadow.frag.spv"));
    // The glow and tone curve beside them too (post.*.spv); without them, the scene goes straight to the screen.
    if (std::ifstream(folder + "post.frag.spv") && std::ifstream(folder + "post.vert.spv"))
        load_post_gpu(d->dev, d->post, read_file(folder + "post.vert.spv"), read_file(folder + "post.frag.spv"));
    if (d->pipe) SDL_ReleaseGPUGraphicsPipeline(d->dev, d->pipe);
    d->pipe = nullptr;
}

int Video::upload(const Mesh& m) {
    GpuMesh mg;
    Uint32 tv = Uint32(m.vertices.size() * sizeof(Vertex)), tidx = Uint32(m.indices.size() * 4);
    SDL_GPUBufferCreateInfo bi{SDL_GPU_BUFFERUSAGE_VERTEX, tv, 0};
    mg.vb = SDL_CreateGPUBuffer(d->dev, &bi);
    bi.usage = SDL_GPU_BUFFERUSAGE_INDEX, bi.size = tidx;
    mg.ib = SDL_CreateGPUBuffer(d->dev, &bi);
    require(mg.vb && mg.ib, "memoria da malha");
    SDL_GPUTransferBufferCreateInfo ti{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, tv + tidx, 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(d->dev, &ti);
    auto* p = static_cast<Uint8*>(SDL_MapGPUTransferBuffer(d->dev, tb, false));
    std::memcpy(p, m.vertices.data(), tv);
    std::memcpy(p + tv, m.indices.data(), tidx);
    SDL_UnmapGPUTransferBuffer(d->dev, tb);
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(d->dev);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation from{tb, 0};
    SDL_GPUBufferRegion to{mg.vb, 0, tv};
    SDL_UploadToGPUBuffer(cp, &from, &to, false);
    from.offset = tv, to = {mg.ib, 0, tidx};
    SDL_UploadToGPUBuffer(cp, &from, &to, false);
    SDL_EndGPUCopyPass(cp);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(d->dev, tb);  // freed by SDL when the copy is done: no need to wait for the card
    mg.index_count = Uint32(m.indices.size());
    mg.texture = m.texture, mg.normal_map = m.normal_map, mg.rough_map = m.rough_map;
    mg.tile[0] = m.tile[0], mg.tile[1] = m.tile[1];
    for (const Vertex& v : m.vertices)
        mg.radius = std::fmax(mg.radius, std::sqrt(v.pos[0] * v.pos[0] + v.pos[1] * v.pos[1] + v.pos[2] * v.pos[2]));
    for (size_t i = 0; i < d->meshes.size(); i++)
        if (!d->meshes[i].vb) {
            d->meshes[i] = mg;
            return int(i);
        }
    d->meshes.push_back(mg);
    return int(d->meshes.size() - 1);
}

void Video::release_mesh(int mesh) {
    if (mesh < 0 || mesh >= int(d->meshes.size()) || !d->meshes[size_t(mesh)].vb) return;
    GpuMesh& m = d->meshes[size_t(mesh)];
    SDL_ReleaseGPUBuffer(d->dev, m.vb), SDL_ReleaseGPUBuffer(d->dev, m.ib);
    m = GpuMesh{};
}

FrameStats Video::stats() const { return d->stats; }

Image Video::photo(int width, int height, const View& v, const std::vector<DrawItem>& scene, const Lighting& light,
                   const Overlay& overlay, const std::vector<SkinnedItem>& skinned) {
    const auto format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = format, ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    ti.width = Uint32(width), ti.height = Uint32(height), ti.layer_count_or_depth = 1, ti.num_levels = 1;
    SDL_GPUTexture* target = SDL_CreateGPUTexture(d->dev, &ti);
    SDL_GPUTransferBufferCreateInfo bi{SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, Uint32(width * height * 4), 0};
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(d->dev, &bi);
    require(target && tb, "textura da foto");
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(d->dev);
    d->draw(cmd, target, format, ti.width, ti.height, v, scene, light, overlay, skinned);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureRegion reg{};
    reg.texture = target, reg.w = ti.width, reg.h = ti.height, reg.d = 1;
    SDL_GPUTextureTransferInfo tt{};
    tt.transfer_buffer = tb;
    SDL_DownloadFromGPUTexture(cp, &reg, &tt);
    SDL_EndGPUCopyPass(cp);
    SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
    SDL_WaitForGPUFences(d->dev, true, &fence, 1);
    SDL_ReleaseGPUFence(d->dev, fence);
    Image img;
    img.width = width, img.height = height;
    auto* px = static_cast<Uint8*>(SDL_MapGPUTransferBuffer(d->dev, tb, false));
    img.rgba.assign(px, px + size_t(width) * height * 4);
    SDL_UnmapGPUTransferBuffer(d->dev, tb);
    SDL_ReleaseGPUTransferBuffer(d->dev, tb);
    SDL_ReleaseGPUTexture(d->dev, target);
    return img;
}

void Video::open_window(int width, int height, const std::string& title, bool background) {
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | (background ? SDL_WINDOW_NOT_FOCUSABLE : SDL_WINDOW_MAXIMIZED);
    d->window = SDL_CreateWindow(title.c_str(), width, height, flags);
    require(d->window, "janela");
    require(SDL_ClaimWindowForGPUDevice(d->dev, d->window), "ligar janela ao video");
}

void Video::frame(const View& v, const std::vector<DrawItem>& scene, const Lighting& light, const Overlay& overlay,
                  const std::vector<SkinnedItem>& skinned) {
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(d->dev);
    SDL_GPUTexture* target = nullptr;
    Uint32 l = 0, a = 0;
    require(SDL_WaitAndAcquireGPUSwapchainTexture(cmd, d->window, &target, &l, &a), "imagem da janela");
    if (target) d->draw(cmd, target, SDL_GetGPUSwapchainTextureFormat(d->dev, d->window), l, a, v, scene, light, overlay, skinned);
    if (target && d->layer) d->layer->draw(cmd, target);
    SDL_SubmitGPUCommandBuffer(cmd);
}

void Video::load_overlay(const std::string& vert_spv, const std::string& frag_spv, const std::string& font_ttf) {
    d->font.load(font_ttf);
    load_overlay_gpu(d->dev, d->overlay_gpu, read_file(vert_spv), read_file(frag_spv), d->font);
}

void Video::load_pictures(const std::string& frag_spv, const std::string& folder) {
    load_picture_gpu(d->dev, d->overlay_gpu, read_file(frag_spv), folder);
}

void Video::load_veil(const std::string& vert_spv, const std::string& frag_spv) {
    load_veil_gpu(d->dev, d->veil_gpu, read_file(vert_spv), read_file(frag_spv));
}

const Font& Video::font() const { return d->font; }

void Video::load_skinned_shaders(const std::string& vert_spv, const std::string& frag_spv) {
    load_skinned_gpu(d->dev, d->skinned_gpu, read_file(vert_spv), read_file(frag_spv));
}

int Video::upload_skinned(const std::vector<SkinnedVertex>& vertices, const std::vector<uint32_t>& indices) {
    return upload_skinned_mesh(d->dev, d->skinned_gpu, vertices, indices);
}

int Video::upload_texture(const Image& img) { return upload_texture_gpu(d->dev, d->skinned_gpu, img); }

void Video::set_layer(FrameLayer* layer) { d->layer = layer; }
void* Video::native_window() const { return d->window; }
void* Video::native_device() const { return d->dev; }
void* Video::native_texture(int t) const {
    return t >= 0 && size_t(t) < d->skinned_gpu.textures.size() ? d->skinned_gpu.textures[size_t(t)] : nullptr;
}

void Video::window_size(int& width, int& height) const {
    width = height = 0;
    if (d->window) SDL_GetWindowSizeInPixels(d->window, &width, &height);
}

void Video::capture_mouse(bool on) {
    if (d->window) SDL_SetWindowRelativeMouseMode(d->window, on);
}
