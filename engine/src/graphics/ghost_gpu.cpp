// The followed character see-through while the eye is close to it (View::solid): its body and what it holds. First only
// their depth, then their color once, mixed with the scene behind: no inside of the body, no grain. Its shadow stays.
#include "video_internal.h"

void as_ghost(SDL_GPUGraphicsPipelineCreateInfo& pi, SDL_GPUColorTargetDescription& color, Pass pass) {
    if (pass == Pass::ghost_depth) color.blend_state.enable_color_write_mask = true, color.blend_state.color_write_mask = 0;
    if (pass == Pass::glass) {  // by the pane's own alpha; the alpha kept for the sky behind (post.frag)
        SDL_GPUColorTargetBlendState& m = color.blend_state;
        m.enable_blend = true;
        m.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA, m.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        m.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE, m.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        m.color_blend_op = m.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL, pi.depth_stencil_state.enable_depth_write = false;
        return;
    }
    if (pass != Pass::ghost) return;
    SDL_GPUColorTargetBlendState& m = color.blend_state;
    m.enable_blend = true;
    m.src_color_blendfactor = m.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_CONSTANT_COLOR;
    m.dst_color_blendfactor = m.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_CONSTANT_COLOR;
    m.color_blend_op = m.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL, pi.depth_stencil_state.enable_depth_write = false;
}

void draw_ghost(SDL_GPUDevice* dev, SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, GhostGpu& g, float solid, SDL_GPUShader* scene_vs,
                SDL_GPUShader* scene_fs, const std::vector<GpuMesh>& meshes, const SceneBatch& batch, SkinnedGpu& skinned,
                const std::vector<SkinnedItem>& items, const Mat4& vp, const LightUniforms& light, SDL_GPUTextureFormat format,
                SDL_GPUTextureFormat depth, const SDL_GPUTextureSamplerBinding& shadow) {
    if (format != g.format || scene_vs != g.scene_vs || skinned.vs != g.skinned_vs) {  // first time, or the shaders were loaded again
        release_ghost_gpu(dev, g, false);
        for (int i = 0; i < 2; i++) {
            const Pass pass = i ? Pass::ghost : Pass::ghost_depth;
            g.scene_pipe[i] = scene_pipeline(dev, scene_vs, scene_fs, format, depth, pass);
            if (skinned.vs) g.skinned_pipe[i] = skinned_pipeline(dev, skinned.vs, skinned.fs, format, depth, pass);
        }
        g.format = format, g.scene_vs = scene_vs, g.skinned_vs = skinned.vs;
    }
    SDL_SetGPUBlendConstants(rp, {solid, solid, solid, solid});
    for (int i = 0; i < 2; i++) {  // the depth of both before the color of either
        SDL_BindGPUGraphicsPipeline(rp, g.scene_pipe[i]);
        SDL_PushGPUFragmentUniformData(cmd, 0, &light, sizeof light);
        draw_scene(rp, cmd, g.instances, meshes, batch, vp, &skinned, &shadow);
        if (!skinned.vs || !skinned.bones) continue;
        SDL_BindGPUGraphicsPipeline(rp, g.skinned_pipe[i]);
        SDL_PushGPUFragmentUniformData(cmd, 0, &light, sizeof light);
        draw_characters(rp, cmd, skinned, items, vp, &shadow, Which::ghost);
    }
}

void draw_glass(SDL_GPUDevice* dev, SDL_GPURenderPass* rp, SDL_GPUCommandBuffer* cmd, GhostGpu& g, SDL_GPUShader* scene_vs,
                SDL_GPUShader* scene_fs, const std::vector<GpuMesh>& meshes, const SceneBatch& batch, SkinnedGpu& textures,
                const Mat4& vp, const LightUniforms& light, SDL_GPUTextureFormat format, SDL_GPUTextureFormat depth,
                const SDL_GPUTextureSamplerBinding& shadow) {
    if (format != g.format || scene_vs != g.scene_vs) {
        release_ghost_gpu(dev, g, false);
        g.scene_pipe[0] = scene_pipeline(dev, scene_vs, scene_fs, format, depth, Pass::glass);
        g.format = format, g.scene_vs = scene_vs;
    }
    SDL_BindGPUGraphicsPipeline(rp, g.scene_pipe[0]);
    SDL_PushGPUFragmentUniformData(cmd, 0, &light, sizeof light);
    draw_scene(rp, cmd, g.instances, meshes, batch, vp, &textures, &shadow);
}

void release_ghost_gpu(SDL_GPUDevice* dev, GhostGpu& g, bool all) {
    for (int i = 0; i < 2; i++) {
        if (g.scene_pipe[i]) SDL_ReleaseGPUGraphicsPipeline(dev, g.scene_pipe[i]), g.scene_pipe[i] = nullptr;
        if (g.skinned_pipe[i]) SDL_ReleaseGPUGraphicsPipeline(dev, g.skinned_pipe[i]), g.skinned_pipe[i] = nullptr;
    }
    if (all) release_scene_gpu(dev, g.instances), g = GhostGpu{};
}
