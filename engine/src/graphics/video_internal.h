// Video internals, shared by video.cpp (3D scene) and the *_gpu.cpp files.
// So estes arquivos veem o SDL.
#pragma once
#include "light_gpu.h"
#include "video.h"
#include <SDL3/SDL.h>
#include <cmath>
#include <cstring>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

inline void require(bool ok, const char* desc) {
    if (!ok) throw std::runtime_error(std::string(desc) + ": " + SDL_GetError());
}

struct GpuMesh {
    SDL_GPUBuffer *vb = nullptr, *ib = nullptr;
    Uint32 index_count = 0;
    float radius = 0;  // bounding sphere around the mesh origin (for culling)
    int texture = -1;  // scene meshes: texture number (textures live with the characters' ones)
    int normal_map = -1;  // scene meshes: their relief texture (-1 = none)
    int rough_map = -1;   // scene meshes: their shine texture (-1 = none)
    float tile[2] = {0, 0};  // as Mesh::tile
};

// Scene in batches (scene_gpu.cpp): one draw call per mesh, objects outside the view skipped.
struct SceneGpu {
    SDL_GPUBuffer* instances = nullptr;
    Uint32 capacity = 0;
};
struct SceneBatch {
    std::vector<std::pair<int, Uint32>> groups;  // mesh, instance count (in buffer order)
    Uint32 drawn = 0, culled = 0;
};
enum class Pass { normal, ghost_depth, ghost, glass };  // what a pipeline is for (ghost_gpu.cpp: a see-through character)
enum class Which { all, solid, ghost, glass };    // which items: those marked 'ghost', the others, all (no panes); the panes
SceneBatch prepare_scene(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, SceneGpu& g, const std::vector<GpuMesh>& meshes,
                         const Mat4& vp, const std::vector<DrawItem>& scene, Which which = Which::all);
struct SkinnedGpu;
// 'textures': where the meshes' textures are (with the characters' ones).
// 'textures' null: only depth (the shadow map), no samplers bound.
void draw_scene(SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, const SceneGpu& g, const std::vector<GpuMesh>& meshes,
                const SceneBatch& b, const Mat4& vp, const SkinnedGpu* textures, const SDL_GPUTextureSamplerBinding* shadow);
// Pipeline for the scene's vertices. 'color' INVALID: depth only, pushed back a little (the shadow map).
SDL_GPUGraphicsPipeline* scene_pipeline(SDL_GPUDevice* dev, SDL_GPUShader* vs, SDL_GPUShader* fs, SDL_GPUTextureFormat color,
                                        SDL_GPUTextureFormat depth, Pass pass = Pass::normal);
void release_scene_gpu(SDL_GPUDevice* dev, SceneGpu& g);
Uint32 instance_stride();

// Animated characters (skinned_gpu.cpp): bones of all characters of the frame in one storage buffer.
struct SkinnedGpu {
    SDL_GPUShader *vs = nullptr, *fs = nullptr;
    SDL_GPUGraphicsPipeline* pipe = nullptr;
    SDL_GPUGraphicsPipeline* shadow_pipe = nullptr;  // depth seen from the sun
    SDL_GPUTextureFormat pipe_format = SDL_GPU_TEXTUREFORMAT_INVALID;
    std::vector<GpuMesh> meshes;
    std::vector<SDL_GPUTexture*> textures;
    SDL_GPUTexture* white = nullptr;
    SDL_GPUSampler* sampler = nullptr;
    SDL_GPUBuffer* bones = nullptr;
    Uint32 capacity = 0;
};
void load_skinned_gpu(SDL_GPUDevice* dev, SkinnedGpu& g, const std::vector<unsigned char>& vert,
                      const std::vector<unsigned char>& frag);
int upload_skinned_mesh(SDL_GPUDevice* dev, SkinnedGpu& g, const std::vector<SkinnedVertex>& vertices,
                        const std::vector<uint32_t>& indices);
int upload_texture_gpu(SDL_GPUDevice* dev, SkinnedGpu& g, const Image& img);
// The sampler and the white texture (for meshes without one); made once, by whoever needs them first.
void ensure_texture_basics(SDL_GPUDevice* dev, SkinnedGpu& g);
// Before the render pass: copies the bones to the card. Returns how many characters will be drawn.
Uint32 prepare_skinned(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, SkinnedGpu& g, const std::vector<SkinnedItem>& items);
// Inside the scene's render pass (same depth). 'light' is pushed again for this pipeline.
void draw_skinned(SDL_GPUDevice* dev, SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, SkinnedGpu& g,
                  const std::vector<SkinnedItem>& items, const Mat4& vp, const LightUniforms& light,
                  SDL_GPUTextureFormat format, SDL_GPUTextureFormat depth_format, const SDL_GPUTextureSamplerBinding& shadow, Which which);
// The characters' pipeline ('format' INVALID: depth only) and their drawing with the pipeline bound ('shadow' null: no images).
SDL_GPUGraphicsPipeline* skinned_pipeline(SDL_GPUDevice* dev, SDL_GPUShader* vs, SDL_GPUShader* fs, SDL_GPUTextureFormat format,
                                          SDL_GPUTextureFormat depth, Pass pass = Pass::normal);
void draw_characters(SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, SkinnedGpu& g, const std::vector<SkinnedItem>& items,
                     const Mat4& vp, const SDL_GPUTextureSamplerBinding* shadow, Which which);
// Inside the shadow map's pass: the characters' depth seen from the sun ('fs': the shadow shader).
void draw_skinned_shadow(SDL_GPUDevice* dev, SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, SkinnedGpu& g,
                         const std::vector<SkinnedItem>& items, const Mat4& vp, SDL_GPUShader* fs, SDL_GPUTextureFormat depth_format);
void release_skinned_gpu(SDL_GPUDevice* dev, SkinnedGpu& g);

// Sun shadows (shadow_gpu.cpp).
constexpr Uint32 SHADOW_SIZE = 4096;  // the sun's square of the shadow map; a lamp's is a quarter of its side
struct ShadowGpu {
    SDL_GPUShader* fs = nullptr;
    SDL_GPUShader* scene_vs = nullptr;  // the scene shader the pipeline was made with
    SDL_GPUGraphicsPipeline* scene_pipe = nullptr;
    SDL_GPUTexture* map = nullptr;
    SDL_GPUSampler* sampler = nullptr;
    SDL_GPUTextureFormat format = SDL_GPU_TEXTUREFORMAT_INVALID;
    SceneGpu instances;  // apart from the scene's: both are filled before either pass
    Mat4 vp;
    Uint32 height = 0;  // of the map: the sun's, and the lamps' squares under it when there are lamps
    SceneGpu lamp_instances[Lighting::MOST_LAMPS];
    Mat4 lamp_vp[Lighting::MOST_LAMPS];
    SceneGpu rain_instances, ground_instances;  // the pieces, the ground seen from above (wet ground)
    Mat4 rain_vp;
    bool rain = false;
};
Mat4 sun_view_projection(const float center[3], const float way[3], float half, Uint32 size);
// Where the rain's square is in the map (top, height, width: 0 to 1) and its slack in depth (0: no rain square).
void rain_place(const ShadowGpu& s, float out[4]);
void load_shadow_shader(SDL_GPUDevice* dev, ShadowGpu& s, const std::vector<unsigned char>& frag);
// Before the scene's pass: what the sun sees around 'center' into the map. Returns it for the scene shaders.
SDL_GPUTextureSamplerBinding draw_shadows(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, ShadowGpu& s, SDL_GPUShader* scene_vs,
                                          const std::vector<GpuMesh>& meshes, const std::vector<DrawItem>& scene,
                                          SkinnedGpu& skinned_gpu, const std::vector<SkinnedItem>& skinned, bool characters,
                                          const float center[3], const Lighting& light);
void release_shadow_gpu(SDL_GPUDevice* dev, ShadowGpu& s);

// Texto e barras por cima da cena (overlay_gpu.cpp).
struct OverlayGpu {
    SDL_GPUShader *vs = nullptr, *fs = nullptr;
    SDL_GPUGraphicsPipeline* pipe = nullptr;
    SDL_GPUTextureFormat pipe_format = SDL_GPU_TEXTUREFORMAT_INVALID;
    SDL_GPUTexture* atlas = nullptr;
    SDL_GPUSampler* sampler = nullptr;
    SDL_GPUBuffer* vb = nullptr;
    Uint32 vb_size = 0;
    SDL_GPUShader* picture_fs = nullptr;  // Overlay::Picture: its image times the color
    SDL_GPUGraphicsPipeline* picture_pipe = nullptr;
    std::string picture_folder;
    std::map<std::string, SDL_GPUTexture*> pictures;  // by file; nullptr: could not be read
};
void load_overlay_gpu(SDL_GPUDevice* dev, OverlayGpu& t, const std::vector<unsigned char>& vert,
                       const std::vector<unsigned char>& frag, const Font& font);
// Draws over what is already in the target. Before the render pass: copies vertices to the GPU.
void draw_overlay(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, OverlayGpu& t, SDL_GPUTexture* target,
                   SDL_GPUTextureFormat format, Uint32 l, Uint32 a, const Overlay& overlay, const Font& font);
void load_picture_gpu(SDL_GPUDevice* dev, OverlayGpu& t, const std::vector<unsigned char>& frag, const std::string& folder);
void release_overlay_gpu(SDL_GPUDevice* dev, OverlayGpu& t);

// See-through triangles in the world (veil_gpu.cpp): copied before the scene's pass, drawn last in it.
struct VeilGpu {
    SDL_GPUShader *vs = nullptr, *fs = nullptr;
    SDL_GPUGraphicsPipeline* pipe = nullptr;
    SDL_GPUTextureFormat pipe_format = SDL_GPU_TEXTUREFORMAT_INVALID;
    SDL_GPUBuffer* vb = nullptr;
    Uint32 vb_size = 0;
};
void load_veil_gpu(SDL_GPUDevice* dev, VeilGpu& t, const std::vector<unsigned char>& vert, const std::vector<unsigned char>& frag);
Uint32 prepare_veil(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, VeilGpu& t, const std::vector<VeilVertex>& v);
void draw_veil(SDL_GPUDevice* dev, SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, VeilGpu& t, Uint32 count,
               const Mat4& vp, SDL_GPUTextureFormat format, SDL_GPUTextureFormat depth);
void release_veil_gpu(SDL_GPUDevice* dev, VeilGpu& t);

// The followed character see-through (ghost_gpu.cpp): after everything solid. 'batch': its things of the scene, in g.instances.
struct GhostGpu {
    SDL_GPUGraphicsPipeline *scene_pipe[2] = {nullptr, nullptr}, *skinned_pipe[2] = {nullptr, nullptr};  // depth, then color
    SDL_GPUTextureFormat format = SDL_GPU_TEXTUREFORMAT_INVALID;
    SDL_GPUShader *scene_vs = nullptr, *skinned_vs = nullptr;  // what the pipelines were made with
    SceneGpu instances;
};
void as_ghost(SDL_GPUGraphicsPipelineCreateInfo& pi, SDL_GPUColorTargetDescription& color, Pass pass);
void draw_ghost(SDL_GPUDevice* dev, SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, GhostGpu& g, float solid, SDL_GPUShader* scene_vs,
                SDL_GPUShader* scene_fs, const std::vector<GpuMesh>& meshes, const SceneBatch& batch, SkinnedGpu& skinned,
                const std::vector<SkinnedItem>& items, const Mat4& vp, const LightUniforms& light, SDL_GPUTextureFormat format,
                SDL_GPUTextureFormat depth, const SDL_GPUTextureSamplerBinding& shadow);
void release_ghost_gpu(SDL_GPUDevice* dev, GhostGpu& g, bool all = true);
// Window panes (DrawItem::glass), inside the scene's pass after the rest: blended by the alpha scene.frag gives them.
void draw_glass(SDL_GPUDevice* dev, SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, GhostGpu& g, SDL_GPUShader* scene_vs,
                SDL_GPUShader* scene_fs, const std::vector<GpuMesh>& meshes, const SceneBatch& batch, SkinnedGpu& textures,
                const Mat4& vp, const LightUniforms& light, SDL_GPUTextureFormat format, SDL_GPUTextureFormat depth,
                const SDL_GPUTextureSamplerBinding& shadow);

// After the scene (post_gpu.cpp): glow around bright things, exposure, tone curve. No shaders loaded: scene drawn
// straight into the target, as before.
struct PostGpu {
    static constexpr int LEVELS = 5;  // halvings for the glow: 1/2 to 1/32 of the screen
    SDL_GPUShader *vs = nullptr, *fs = nullptr;
    SDL_GPUGraphicsPipeline *down = nullptr, *up = nullptr, *final = nullptr, *sky = nullptr, *tone = nullptr;  // tone: the final one into 'toned', when edges are smoothed after
    SDL_GPUTextureFormat final_format = SDL_GPU_TEXTUREFORMAT_INVALID;
    SDL_GPUSampler *sampler = nullptr, *nearest = nullptr;
    SDL_GPUTexture* scene = nullptr;  // the scene, with room above 1
    SDL_GPUTexture* toned = nullptr;  // the finished picture, before its edges are smoothed (made when asked)
    Uint32 w = 0, h = 0;
    SDL_GPUTexture* levels[LEVELS] = {};
    Uint32 level_w[LEVELS] = {}, level_h[LEVELS] = {};
    SDL_GPUTexture* shade[2] = {};  // corner shade, half size: as found, blurred
    Uint32 shade_w = 0, shade_h = 0;
};
// The camera, for the corner shade: half the view's width and height at 1 m, near and far; the scene's depth (null: no shade).
struct PostView {
    float half_wide = 1, half_tall = 1, near = 0.25f, far = 300;
    SDL_GPUTexture* depth = nullptr;
    float right[3] = {1, 0, 0}, up[3] = {0, 1, 0}, ahead[3] = {0, 0, -1};  // the camera's sides (for the sky)
    float eye[3] = {0, 0, 0}, vp[16] = {};  // its place, world to screen (the puddles' mirror)
    SDL_GPUTextureSamplerBinding rain{};  // the shadow map (its rain square: where puddles may be)
    float rain_vp[16] = {}, rain_place[4] = {};
};
SDL_GPUTextureFormat post_format();
void load_post_gpu(SDL_GPUDevice* dev, PostGpu& p, const std::vector<unsigned char>& vert, const std::vector<unsigned char>& frag);
SDL_GPUTexture* post_scene_image(SDL_GPUDevice* dev, PostGpu& p, Uint32 w, Uint32 h);  // where the scene is drawn
// Into 'target': the scene with its glow, exposure and tone curve.
void draw_post(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, PostGpu& p, SDL_GPUTexture* target, SDL_GPUTextureFormat format,
               Uint32 out_w, Uint32 out_h, const Lighting& l, const PostView& v);
void release_post_gpu(SDL_GPUDevice* dev, PostGpu& p);

struct Video::Impl {
    static constexpr float NEAR = 0.25f, FAR = 300;  // the camera's depth range (m)
    SDL_GPUDevice* dev = nullptr;
    SDL_Window* window = nullptr;
    SDL_GPUShader *vs = nullptr, *fs = nullptr;
    SDL_GPUGraphicsPipeline* pipe = nullptr;
    SDL_GPUTextureFormat pipe_format = SDL_GPU_TEXTUREFORMAT_INVALID;
    std::vector<GpuMesh> meshes;
    SDL_GPUTexture* depth = nullptr;
    Uint32 depth_w = 0, depth_h = 0;
    bool depth_read = false;  // the depth can be read by a shader
    OverlayGpu overlay_gpu;
    VeilGpu veil_gpu;
    SceneGpu scene_gpu;
    SkinnedGpu skinned_gpu;
    ShadowGpu shadow;
    GhostGpu ghost;
    GhostGpu glass;  // the panes, after the rest: see-through by their own alpha (scene.frag)
    PostGpu post;
    FrameStats stats;
    Font font;
    FrameLayer* layer = nullptr;

    void pipeline(SDL_GPUTextureFormat format) {
        if (pipe && format == pipe_format) return;
        if (pipe) SDL_ReleaseGPUGraphicsPipeline(dev, pipe);
        pipe = scene_pipeline(dev, vs, fs, format, depth_format());
        pipe_format = format;
    }

    // Depth with 32 bits (16 made far surfaces flicker); falls back if the card lacks it.
    SDL_GPUTextureFormat depth_format() const {
        for (auto f : {SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTUREFORMAT_D24_UNORM})
            if (SDL_GPUTextureSupportsFormat(dev, f, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET)) return f;
        return SDL_GPU_TEXTUREFORMAT_D16_UNORM;
    }

    void ensure_depth(Uint32 l, Uint32 a) {
        if (depth && l == depth_w && a == depth_h) return;
        if (depth) SDL_ReleaseGPUTexture(dev, depth);
        SDL_GPUTextureCreateInfo ti{};
        ti.type = SDL_GPU_TEXTURETYPE_2D, ti.format = depth_format();
        ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        // Read after the scene for the corner shade, when the card allows it.
        depth_read = SDL_GPUTextureSupportsFormat(dev, ti.format, SDL_GPU_TEXTURETYPE_2D, ti.usage | SDL_GPU_TEXTUREUSAGE_SAMPLER);
        if (depth_read) ti.usage |= SDL_GPU_TEXTUREUSAGE_SAMPLER;
        ti.width = l, ti.height = a, ti.layer_count_or_depth = 1, ti.num_levels = 1;
        depth = SDL_CreateGPUTexture(dev, &ti);
        require(depth, "textura de profundidade");
        depth_w = l, depth_h = a;
    }

    void draw(SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* target, SDL_GPUTextureFormat format, Uint32 l, Uint32 a,
                  const View& v, const std::vector<DrawItem>& scene, const Lighting& light, const Overlay& overlay,
                  const std::vector<SkinnedItem>& skinned) {
        if (!vs) throw std::runtime_error("faltam os shaders antes de desenhar");
        SDL_GPUTexture* const out = target;
        const SDL_GPUTextureFormat out_format = format;
        const Uint32 out_w = l, out_h = a;
        if (post.fs && light.tone) {  // the scene may be larger than the screen (picture_scale)
            l = Uint32(float(l) * light.picture_scale), a = Uint32(float(a) * light.picture_scale);
            target = post_scene_image(dev, post, l, a), format = post_format();
        }
        pipeline(format);
        ensure_depth(l, a);
        float eye[3];
        v.eye(eye);
        Mat4 vp = Mat4::perspective(FIELD_OF_VIEW, float(l) / float(a), NEAR, FAR) * Mat4::look_at(eye, v.target);
        const Which whole = v.solid < 1 ? Which::solid : Which::all;
        SceneBatch batch = prepare_scene(dev, cmd, scene_gpu, meshes, vp, scene, whole);  // before the render pass
        const bool see_through = v.solid < 1 && v.solid > 0.02f;  // less than that: only its shadow
        const SceneBatch ghosts = see_through ? prepare_scene(dev, cmd, ghost.instances, meshes, vp, scene, Which::ghost) : SceneBatch{};
        const Uint32 characters = skinned_gpu.vs ? prepare_skinned(dev, cmd, skinned_gpu, skinned) : 0;
        const SceneBatch panes = prepare_scene(dev, cmd, glass.instances, meshes, vp, scene, Which::glass);
        const Uint32 veiled = prepare_veil(dev, cmd, veil_gpu, overlay.veil);
        SDL_GPUTextureSamplerBinding sun{};
        if (shadow.fs) sun = draw_shadows(dev, cmd, shadow, vs, meshes, scene, skinned_gpu, skinned, characters > 0, v.target, light);
        stats.drawn = batch.drawn + characters, stats.culled = batch.culled;
        stats.batches = Uint32(batch.groups.size()) + characters;
        SDL_GPUColorTargetInfo ct{};
        ct.texture = target, ct.clear_color = {light.sky[0], light.sky[1], light.sky[2], 1};
        if (target != out) ct.clear_color = {0, 0, 0, 0};  // see-through: the sky goes behind after (post.frag)
        ct.load_op = SDL_GPU_LOADOP_CLEAR, ct.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPUDepthStencilTargetInfo pt{};
        pt.texture = depth, pt.clear_depth = 1;
        pt.load_op = SDL_GPU_LOADOP_CLEAR, pt.store_op = target != out && depth_read ? SDL_GPU_STOREOP_STORE : SDL_GPU_STOREOP_DONT_CARE;
        SDL_GPURenderPass* rp = SDL_BeginGPURenderPass(cmd, &ct, 1, &pt);
        SDL_BindGPUGraphicsPipeline(rp, pipe);
        LightUniforms ul = prepare_lighting(light, eye);
        for (int i = 0; i < 3; i++) ul.cut_at[i] = v.cut_at[i];
        ul.cut_at[3] = v.cut, ul.cut_size[0] = v.cut_wide, ul.cut_size[1] = v.cut_tall;
        if (shadow.fs) {
            std::memcpy(ul.sun_vp, shadow.vp.m, sizeof ul.sun_vp);
            ul.shadow[0] = 1.0f / SHADOW_SIZE, ul.shadow[1] = 1, ul.shadow[2] = 0.06f, ul.shadow[3] = float(SHADOW_SIZE) / float(shadow.height);
            for (int k = 0; k < Lighting::MOST_LAMPS; k++) std::memcpy(ul.lamp_vp[k], shadow.lamp_vp[k].m, sizeof ul.lamp_vp[k]);
            std::memcpy(ul.rain_vp, shadow.rain_vp.m, sizeof ul.rain_vp), rain_place(shadow, ul.rain);
        } else {
            sun = {skinned_gpu.white, skinned_gpu.sampler};  // not asked: any image fills the place
        }
        SDL_PushGPUFragmentUniformData(cmd, 0, &ul, sizeof ul);
        draw_scene(rp, cmd, scene_gpu, meshes, batch, vp, &skinned_gpu, &sun);
        if (characters) draw_skinned(dev, rp, cmd, skinned_gpu, skinned, vp, ul, format, depth_format(), sun, whole);
        if (see_through) draw_ghost(dev, rp, cmd, ghost, v.solid, vs, fs, meshes, ghosts, skinned_gpu, skinned, vp, ul, format, depth_format(), sun);
        if (panes.drawn) draw_glass(dev, rp, cmd, glass, vs, fs, meshes, panes, skinned_gpu, vp, ul, format, depth_format(), sun);
        draw_veil(dev, rp, cmd, veil_gpu, veiled, vp, format, depth_format());
        SDL_EndGPURenderPass(rp);
        if (target != out) {
            PostView pv;
            pv.half_tall = std::tan(FIELD_OF_VIEW / 2), pv.half_wide = pv.half_tall * float(l) / float(a);
            pv.near = NEAR, pv.far = FAR, pv.depth = depth_read ? depth : nullptr;
            float f[3] = {v.target[0] - eye[0], v.target[1] - eye[1], v.target[2] - eye[2]};
            const float fl = std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
            for (float& x : f) x /= fl;
            float r[3] = {-f[2], 0, f[0]};  // ahead × up
            const float rl = std::sqrt(r[0] * r[0] + r[2] * r[2]);
            r[0] /= rl, r[2] /= rl;
            for (int i = 0; i < 3; i++) pv.ahead[i] = f[i], pv.right[i] = r[i], pv.eye[i] = eye[i];
            std::memcpy(pv.vp, vp.m, sizeof pv.vp);
            if (shadow.fs && shadow.rain) pv.rain = sun, std::memcpy(pv.rain_vp, ul.rain_vp, sizeof pv.rain_vp), std::memcpy(pv.rain_place, ul.rain, sizeof pv.rain_place);
            pv.up[0] = r[1] * f[2] - r[2] * f[1], pv.up[1] = r[2] * f[0] - r[0] * f[2], pv.up[2] = r[0] * f[1] - r[1] * f[0];
            draw_post(dev, cmd, post, out, out_format, out_w, out_h, light, pv);
        }
        if (!overlay.empty() && overlay_gpu.vs) draw_overlay(dev, cmd, overlay_gpu, out, out_format, out_w, out_h, overlay, font);
    }
};

