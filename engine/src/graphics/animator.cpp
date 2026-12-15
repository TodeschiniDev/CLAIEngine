// Animation playback with ozz-animation runtime jobs: sample each layer, blend, local -> model, skin.
#include "animator_internal.h"
#include "ozz/animation/runtime/animation.h"
#include "ozz/animation/runtime/blending_job.h"
#include "ozz/animation/runtime/local_to_model_job.h"
#include "ozz/animation/runtime/sampling_job.h"
#include "ozz/animation/runtime/skeleton.h"
#include "ozz/base/maths/soa_transform.h"
#include <algorithm>
#include <cstring>

using animator_detail::cols;
using animator_detail::Layer;
using animator_detail::mul;

Animator::Animator(const CharacterAsset& c) : d(std::make_unique<Impl>(c)) { update(0); }
Animator::~Animator() = default;

const std::string& Animator::playing() const { return d->now.clip; }

void Animator::upper_body(const std::string& clip, const std::string& from, bool loop, float fade_seconds, Pace pace, float phase) {
    d->upper_fade = std::max(0.01f, fade_seconds);
    auto it = d->c.clips.find(clip);
    const size_t plus = from.find('+');
    const int root = clip.empty() ? -1 : find_joint(from.substr(0, plus)), second = plus == std::string::npos || root < 0 ? root : find_joint(from.substr(plus + 1));
    d->upper_on = it != d->c.clips.end() && root >= 0;
    if (d->upper_on) d->upper_root[0] = root, d->upper_root[1] = second, d->pace = pace, d->phase = phase;  // off: as it was, fading out
    if (!d->upper_on || clip == d->upper.clip) return;
    d->upper.clip = clip, d->upper.anim = it->second.get(), d->upper.time = 0, d->upper.loop = loop;
    const auto parents = d->c.skeleton->joint_parents();
    for (size_t j = 0; j < d->mask.size(); j++)  // parents come before children
        d->mask[j] = int(j) == root || int(j) == second || (parents[j] >= 0 && d->mask[size_t(parents[j])] > 0) ? 1.0f : 0.0f;
}

void Animator::pose_changed() {
    ozz::animation::LocalToModelJob ltm;
    ltm.skeleton = d->c.skeleton.get();
    ltm.input = ozz::make_span(d->blended);
    ltm.output = ozz::make_span(d->model);
    ltm.Run();
    for (size_t k = 0; k < skin_.size(); k++) skin_[k] = mul(cols(d->model[size_t(d->c.skin_joint[k])]), d->c.inverse_bind[k]);
}

float Animator::length(const std::string& clip) const {
    auto it = d->c.clips.find(clip);
    return it == d->c.clips.end() ? 0 : it->second->duration();
}

void Animator::play(const std::string& clip, bool loop, float fade_seconds, float from) {
    if (clip == d->now.clip) return;
    auto it = d->c.clips.find(clip);
    if (it == d->c.clips.end()) return;
    std::swap(d->before, d->now);
    d->now.clip = clip, d->now.anim = it->second.get(), d->now.time = std::min(from, it->second->duration()), d->now.loop = loop;
    d->now.weight = d->before.anim ? 0 : 1;
    d->fade = std::max(0.01f, fade_seconds);
}

void Animator::hold(float time, float weight) {
    if (!d->now.anim) return;
    d->now.time = std::clamp(time, 0.0f, d->now.anim->duration());
    d->now.weight = std::clamp(weight, 0.0f, 1.0f);
}

void Animator::update(float dt, float rate) {
    for (Layer* l : {&d->now, &d->before, &d->upper}) {
        if (!l->anim) continue;
        const float dur = l->anim->duration();
        l->time += dt * rate;
        l->time = l->loop ? std::fmod(l->time, dur) : std::min(l->time, dur);
    }
    if (d->pace != Pace::own && d->upper.anim && d->now.anim) {
        const float legs = d->now.anim->duration(), arms = d->upper.anim->duration();
        const bool still = d->pace == Pace::still;
        d->breath = std::fmod(d->breath + dt * 1.6f, 6.2831853f);
        const float want = d->phase + (still ? 0.015f * std::sin(d->breath) : d->now.time / legs);
        // Another walk, or stopping: the arms glide to their new place in the cycle, the short way round.
        const float at = d->upper.time / arms - (still ? dt * rate / arms : 0), gap = want - at - std::round(want - at);
        const float next = at + (d->upper.weight > 0 ? gap * std::min(1.0f, dt * 10) : gap);
        d->upper.time = (next - std::floor(next)) * arms;
    }
    d->now.weight = std::min(1.0f, d->now.weight + dt / d->fade);
    d->before.weight = d->before.anim ? 1 - d->now.weight : 0;
    d->upper.weight = std::clamp(d->upper.weight + (d->upper_on ? dt : -dt) / d->upper_fade, 0.0f, 1.0f);
    d->sample(d->now), d->sample(d->before), d->sample(d->upper);
    for (size_t s = 0; s < d->upper_weights.size(); s++) {  // 4 joints per SoA lane
        float up[4] = {0, 0, 0, 0};
        for (size_t k = 0; k < 4 && s * 4 + k < d->mask.size(); k++) up[k] = d->mask[s * 4 + k] * d->upper.weight;
        d->upper_weights[s] = ozz::math::simd_float4::Load(up[0], up[1], up[2], up[3]);
        d->lower_weights[s] = ozz::math::simd_float4::Load(1 - up[0], 1 - up[1], 1 - up[2], 1 - up[3]);
    }

    ozz::animation::BlendingJob::Layer layers[3];
    int n = 0;
    for (Layer* l : {&d->now, &d->before})
        if (l->anim && l->weight > 0) {
            layers[n].weight = l->weight, layers[n].transform = ozz::make_span(l->local);
            if (d->upper.weight > 0) layers[n].joint_weights = ozz::make_span(d->lower_weights);
            n++;
        }
    if (d->upper.anim && d->upper.weight > 0) {
        layers[n].weight = 1, layers[n].transform = ozz::make_span(d->upper.local);
        layers[n].joint_weights = ozz::make_span(d->upper_weights);
        n++;
    }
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
    if (d->pace != Pace::own && d->upper.anim && d->upper.weight > 0) keep_upright();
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

int Animator::parent(int j) const { return d->c.skeleton->joint_parents()[size_t(j)]; }
