// Inside of Animator, shared by animator.cpp (playback) and animator_ik.cpp (arms reaching, hands holding).
#pragma once
#include "animator.h"
#include "humanoid.h"
#include "ozz/animation/runtime/animation.h"
#include "ozz/animation/runtime/sampling_job.h"
#include "ozz/animation/runtime/skeleton.h"
#include "ozz/base/maths/simd_quaternion.h"
#include "ozz/base/maths/soa_transform.h"
#include <array>
#include <memory>
#include <string>
#include <vector>

namespace animator_detail {

struct Layer {
    std::string clip;
    const ozz::animation::Animation* anim = nullptr;
    float time = 0, weight = 0;
    bool loop = true;
    std::vector<ozz::math::SoaTransform> local;
    std::unique_ptr<ozz::animation::SamplingJob::Context> context;
};

inline std::array<float, 16> cols(const ozz::math::Float4x4& m) {
    std::array<float, 16> r;
    for (int c = 0; c < 4; c++) ozz::math::StorePtrU(m.cols[c], &r[size_t(c) * 4]);
    return r;
}

inline std::array<float, 16> mul(const std::array<float, 16>& a, const std::array<float, 16>& b) {
    std::array<float, 16> r{};
    for (int c = 0; c < 4; c++)
        for (int l = 0; l < 4; l++)
            for (int k = 0; k < 4; k++) r[size_t(c) * 4 + size_t(l)] += a[size_t(k) * 4 + size_t(l)] * b[size_t(c) * 4 + size_t(k)];
    return r;
}

}  // namespace animator_detail

struct Animator::Impl {
    const CharacterAsset& c;
    animator_detail::Layer now, before;  // 'before' fades out after a switch
    animator_detail::Layer upper;        // upper body over the legs (weight = how much of it shows)
    bool upper_on = false;
    Pace pace = Pace::own;
    float phase = 0, breath = 0;
    int upper_root[2] = {-1, -1};  // where the upper body begins (the same one twice, or two shoulders)
    float fade = 0.2f, upper_fade = 0.25f;
    std::vector<float> mask;  // per joint: 1 = belongs to the upper body
    std::vector<ozz::math::SimdFloat4> upper_weights, lower_weights;
    std::vector<ozz::math::SoaTransform> blended;
    std::vector<ozz::math::Float4x4> model;
    explicit Impl(const CharacterAsset& a) : c(a) {
        const int soa = c.skeleton->num_soa_joints();
        for (animator_detail::Layer* l : {&now, &before, &upper}) {
            l->local.resize(size_t(soa));
            l->context = std::make_unique<ozz::animation::SamplingJob::Context>(c.skeleton->num_joints());
        }
        blended.resize(size_t(soa));
        mask.assign(size_t(c.skeleton->num_joints()), 0.0f);
        upper_weights.resize(size_t(soa)), lower_weights.resize(size_t(soa));
        model.resize(size_t(c.skeleton->num_joints()));
    }
    void sample(animator_detail::Layer& l) {
        if (!l.anim || l.weight <= 0) return;
        ozz::animation::SamplingJob job;
        job.animation = l.anim, job.context = l.context.get();
        job.ratio = l.anim->duration() > 0 ? l.time / l.anim->duration() : 0;
        job.output = ozz::make_span(l.local);
        job.Run();
    }
};
