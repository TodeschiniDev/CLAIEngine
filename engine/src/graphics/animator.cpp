// Animation playback with ozz-animation runtime jobs: sample each layer, blend, local -> model, skin.
#include "animator.h"
#include "humanoid.h"
#include "ozz/animation/runtime/animation.h"
#include "ozz/animation/runtime/blending_job.h"
#include "ozz/animation/runtime/local_to_model_job.h"
#include "ozz/animation/runtime/sampling_job.h"
#include "ozz/animation/runtime/skeleton.h"
#include "ozz/base/maths/soa_transform.h"
#include <algorithm>
#include <cstring>

namespace {

struct Layer {
    std::string clip;
    const ozz::animation::Animation* anim = nullptr;
    float time = 0, weight = 0;
    bool loop = true;
    std::vector<ozz::math::SoaTransform> local;
    std::unique_ptr<ozz::animation::SamplingJob::Context> context;
};

std::array<float, 16> cols(const ozz::math::Float4x4& m) {
    std::array<float, 16> r;
    for (int c = 0; c < 4; c++) ozz::math::StorePtrU(m.cols[c], &r[size_t(c) * 4]);
    return r;
}

std::array<float, 16> mul(const std::array<float, 16>& a, const std::array<float, 16>& b) {
    std::array<float, 16> r{};
    for (int c = 0; c < 4; c++)
        for (int l = 0; l < 4; l++)
            for (int k = 0; k < 4; k++) r[size_t(c) * 4 + size_t(l)] += a[size_t(k) * 4 + size_t(l)] * b[size_t(c) * 4 + size_t(k)];
    return r;
}

}  // namespace

struct Animator::Impl {
    const CharacterAsset& c;
    Layer now, before;  // 'before' fades out after a switch
    float fade = 0.2f;
    std::vector<ozz::math::SoaTransform> blended;
    std::vector<ozz::math::Float4x4> model;
    explicit Impl(const CharacterAsset& a) : c(a) {
        const int soa = c.skeleton->num_soa_joints();
        for (Layer* l : {&now, &before}) {
            l->local.resize(size_t(soa));
            l->context = std::make_unique<ozz::animation::SamplingJob::Context>(c.skeleton->num_joints());
        }
        blended.resize(size_t(soa));
        model.resize(size_t(c.skeleton->num_joints()));
    }
    void sample(Layer& l) {
        if (!l.anim || l.weight <= 0) return;
        ozz::animation::SamplingJob job;
        job.animation = l.anim, job.context = l.context.get();
        job.ratio = l.anim->duration() > 0 ? l.time / l.anim->duration() : 0;
        job.output = ozz::make_span(l.local);
        job.Run();
    }
};

Animator::Animator(const CharacterAsset& c) : d(std::make_unique<Impl>(c)) { update(0); }
Animator::~Animator() = default;

const std::string& Animator::playing() const { return d->now.clip; }

float Animator::length(const std::string& clip) const {
    auto it = d->c.clips.find(clip);
    return it == d->c.clips.end() ? 0 : it->second->duration();
}

void Animator::play(const std::string& clip, bool loop, float fade_seconds) {
    if (clip == d->now.clip) return;
    auto it = d->c.clips.find(clip);
    if (it == d->c.clips.end()) return;
    std::swap(d->before, d->now);
    d->now.clip = clip, d->now.anim = it->second.get(), d->now.time = 0, d->now.loop = loop;
    d->now.weight = d->before.anim ? 0 : 1;
    d->fade = std::max(0.01f, fade_seconds);
}

void Animator::update(float dt, float rate) {
    for (Layer* l : {&d->now, &d->before}) {
        if (!l->anim) continue;
        const float dur = l->anim->duration();
        l->time += dt * rate;
        l->time = l->loop ? std::fmod(l->time, dur) : std::min(l->time, dur);
    }
    d->now.weight = std::min(1.0f, d->now.weight + dt / d->fade);
    d->before.weight = d->before.anim ? 1 - d->now.weight : 0;
    d->sample(d->now), d->sample(d->before);

    ozz::animation::BlendingJob::Layer layers[2];
    int n = 0;
    for (Layer* l : {&d->now, &d->before})
        if (l->anim && l->weight > 0) layers[n].weight = l->weight, layers[n].transform = ozz::make_span(l->local), n++;
    ozz::animation::BlendingJob blend;
    blend.layers = ozz::span<const ozz::animation::BlendingJob::Layer>(layers, size_t(n));
    blend.rest_pose = d->c.skeleton->joint_rest_poses();
    blend.output = ozz::make_span(d->blended);
    blend.threshold = 0.1f;
    if (n == 0) std::copy(blend.rest_pose.begin(), blend.rest_pose.end(), d->blended.begin());
    else blend.Run();

    ozz::animation::LocalToModelJob ltm;
    ltm.skeleton = d->c.skeleton.get();
    ltm.input = ozz::make_span(d->blended);
    ltm.output = ozz::make_span(d->model);
    ltm.Run();
    skin_.resize(d->c.skin_joint.size());
    for (size_t k = 0; k < skin_.size(); k++) skin_[k] = mul(cols(d->model[size_t(d->c.skin_joint[k])]), d->c.inverse_bind[k]);
}

int Animator::find_joint(const std::string& name) const {
    const auto names = d->c.skeleton->joint_names();
    for (size_t i = 0; i < names.size(); i++)
        if (name == names[i]) return int(i);
    const std::string role = humanoid_name(name.c_str());  // same bone in another rig ("RightHand", "Right_Hand")
    for (size_t i = 0; i < names.size(); i++)
        if (humanoid_name(names[i]) == role) return int(i);
    return -1;
}

std::array<float, 16> Animator::joint(int j) const { return cols(d->model[size_t(j)]); }
