// Animation playback with ozz-animation runtime jobs: sample each layer, blend, local -> model, skin.
#include "animator.h"
#include "humanoid.h"
#include "ozz/animation/runtime/animation.h"
#include "ozz/animation/runtime/blending_job.h"
#include "ozz/animation/runtime/ik_two_bone_job.h"
#include "ozz/animation/runtime/local_to_model_job.h"
#include "ozz/animation/runtime/sampling_job.h"
#include "ozz/animation/runtime/skeleton.h"
#include "ozz/base/maths/simd_quaternion.h"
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
    Layer upper;        // upper body over the legs (weight = how much of it shows)
    bool upper_on = false;
    float fade = 0.2f, upper_fade = 0.25f;
    std::vector<float> mask;  // per joint: 1 = belongs to the upper body
    std::vector<ozz::math::SimdFloat4> upper_weights, lower_weights;
    std::vector<ozz::math::SoaTransform> blended;
    std::vector<ozz::math::Float4x4> model;
    explicit Impl(const CharacterAsset& a) : c(a) {
        const int soa = c.skeleton->num_soa_joints();
        for (Layer* l : {&now, &before, &upper}) {
            l->local.resize(size_t(soa));
            l->context = std::make_unique<ozz::animation::SamplingJob::Context>(c.skeleton->num_joints());
        }
        blended.resize(size_t(soa));
        mask.assign(size_t(c.skeleton->num_joints()), 0.0f);
        upper_weights.resize(size_t(soa)), lower_weights.resize(size_t(soa));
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

void Animator::upper_body(const std::string& clip, const std::string& from, bool loop, float fade_seconds) {
    d->upper_fade = std::max(0.01f, fade_seconds);
    auto it = d->c.clips.find(clip);
    const int root = clip.empty() ? -1 : find_joint(from);
    d->upper_on = it != d->c.clips.end() && root >= 0;
    if (!d->upper_on || clip == d->upper.clip) return;
    d->upper.clip = clip, d->upper.anim = it->second.get(), d->upper.time = 0, d->upper.loop = loop;
    const auto parents = d->c.skeleton->joint_parents();
    for (size_t j = 0; j < d->mask.size(); j++)  // parents come before children
        d->mask[j] = int(j) == root || (parents[j] >= 0 && d->mask[size_t(parents[j])] > 0) ? 1.0f : 0.0f;
}

namespace {

// Turns the local rotation of 'joint' (inside the SoA arrays) by 'q' (as in the ozz samples).
void turn_joint(std::vector<ozz::math::SoaTransform>& locals, int joint, const ozz::math::SimdQuaternion& q) {
    ozz::math::SoaTransform& t = locals[size_t(joint / 4)];
    ozz::math::SimdFloat4 aos[4];
    ozz::math::Transpose4x4(&t.rotation.x, aos);
    ozz::math::SimdQuaternion& r = reinterpret_cast<ozz::math::SimdQuaternion&>(aos[joint % 4]);
    r = r * q;
    ozz::math::Transpose4x4(aos, &t.rotation.x);
}

}  // namespace

void Animator::reach(int end, const float target[3], float weight, bool palm) {
    if (end < 0 || weight <= 0) return;
    const auto parents = d->c.skeleton->joint_parents();
    float aim[3] = {target[0], target[1], target[2]};
    for (int pass = 0; pass < (palm ? 3 : 1); pass++) {
        if (palm) {  // the middle of the finger roots on the target: the wrist goes that much short of it
            float center[3] = {0, 0, 0}, n = 0;
            for (size_t j = 0; j < parents.size(); j++)
                if (parents[j] == end) {
                    const auto m = cols(d->model[j]);
                    for (int i = 0; i < 3; i++) center[i] += m[size_t(12 + i)];
                    n++;
                }
            if (n == 0) break;
            const auto e = cols(d->model[size_t(end)]);
            for (int i = 0; i < 3; i++) aim[i] = target[i] - (center[i] / n - e[size_t(12 + i)]);
        }
        solve(end, aim, weight);
    }
}

void Animator::solve(int end, const float target[3], float weight) {
    const auto parents = d->c.skeleton->joint_parents();
    const int mid = parents[size_t(end)], start = mid >= 0 ? parents[size_t(mid)] : -1;
    if (start < 0) return;
    using namespace ozz::math;
    const SimdFloat4 s = d->model[size_t(start)].cols[3], m = d->model[size_t(mid)].cols[3], e = d->model[size_t(end)].cols[3];
    // Elbow side: where the elbow is now, away from the shoulder-hand line. Bend axis: in the elbow's own space.
    const SimdFloat4 line = NormalizeSafe3(e - s, simd_float4::y_axis());
    const SimdFloat4 out = (m - s) - line * SplatX(Dot3(m - s, line));
    const SimdFloat4 bend = Cross3(m - s, e - m);
    ozz::animation::IKTwoBoneJob ik;
    ik.target = simd_float4::Load(target[0], target[1], target[2], 1);
    ik.pole_vector = NormalizeSafe3(out, -simd_float4::y_axis());
    ik.mid_axis = NormalizeSafe3(TransformVector(Invert(d->model[size_t(mid)]), bend), simd_float4::z_axis());
    ik.weight = std::min(1.0f, weight), ik.soften = 0.97f;
    ik.start_joint = &d->model[size_t(start)], ik.mid_joint = &d->model[size_t(mid)], ik.end_joint = &d->model[size_t(end)];
    SimdQuaternion fix_start, fix_mid;
    ik.start_joint_correction = &fix_start, ik.mid_joint_correction = &fix_mid;
    if (!ik.Run()) return;
    turn_joint(d->blended, start, fix_start);
    turn_joint(d->blended, mid, fix_mid);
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
    for (Layer* l : {&d->now, &d->before, &d->upper}) {
        if (!l->anim) continue;
        const float dur = l->anim->duration();
        l->time += dt * rate;
        l->time = l->loop ? std::fmod(l->time, dur) : std::min(l->time, dur);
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
