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

// Middle of the hand's finger roots (children named as fingers: thumb, index, middle, ring, pinky/little).
bool Animator::palm_center(int hand, float out[3]) const {
    const auto parents = d->c.skeleton->joint_parents();
    const auto names = d->c.skeleton->joint_names();
    float n = 0;
    out[0] = out[1] = out[2] = 0;
    for (size_t j = 0; j < parents.size(); j++) {
        if (parents[j] != hand) continue;
        const std::string role = humanoid_name(names[j]);
        bool finger = false;
        for (const char* f : {"thumb", "index", "middle", "ring", "pinky", "little"}) finger |= role.find(f) != std::string::npos;
        if (!finger) continue;
        const auto m = cols(d->model[j]);
        for (int i = 0; i < 3; i++) out[i] += m[size_t(12 + i)];
        n++;
    }
    if (n == 0) return false;
    for (int i = 0; i < 3; i++) out[i] /= n;
    return true;
}

void Animator::reach(int end, const float target[3], float weight) {
    if (end >= 0 && weight > 0) solve(end, target, weight);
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
    pose_changed();
}

void Animator::pose_changed() {
    ozz::animation::LocalToModelJob ltm;
    ltm.skeleton = d->c.skeleton.get();
    ltm.input = ozz::make_span(d->blended);
    ltm.output = ozz::make_span(d->model);
    ltm.Run();
    for (size_t k = 0; k < skin_.size(); k++) skin_[k] = mul(cols(d->model[size_t(d->c.skin_joint[k])]), d->c.inverse_bind[k]);
}

// Turns the hand (keeping the wrist where it is) so its fingers point along 'fingers' and its palm faces 'facing'.
bool Animator::turn_hand(int hand, const float fingers[3], const float facing[3]) {
    using namespace ozz::math;
    const auto parents = d->c.skeleton->joint_parents();
    const auto names = d->c.skeleton->joint_names();
    // Finger roots: their middle gives where the fingers point; index minus pinky, across the palm.
    float c[3];
    if (!palm_center(hand, c)) return false;
    const SimdFloat4 center = simd_float4::Load(c[0], c[1], c[2], 1);
    SimdFloat4 index = center, pinky = center;
    int found = 0;
    for (size_t j = 0; j < parents.size(); j++) {
        if (parents[j] != hand) continue;
        const SimdFloat4 p = d->model[j].cols[3];
        const std::string role = humanoid_name(names[j]);
        if (role.find("index") != std::string::npos) index = p, found |= 1;
        if (role.find("pinky") != std::string::npos || role.find("little") != std::string::npos) pinky = p, found |= 2;
    }
    if (found != 3) return false;
    const SimdFloat4 wrist = d->model[size_t(hand)].cols[3];
    const SimdFloat4 f0 = NormalizeSafe3(center - wrist, simd_float4::z_axis());
    // Palm side: for a left hand fingers x (index - pinky); mirrored for a right hand.
    const bool left = humanoid_name(names[size_t(hand)]).rfind("left", 0) == 0;
    SimdFloat4 p0 = NormalizeSafe3(Cross3(f0, index - pinky), -simd_float4::y_axis());
    if (!left) p0 = -p0;
    const SimdFloat4 f1 = NormalizeSafe3(simd_float4::Load(fingers[0], fingers[1], fingers[2], 0), f0);
    SimdFloat4 p1 = simd_float4::Load(facing[0], facing[1], facing[2], 0);
    p1 = NormalizeSafe3(p1 - f1 * SplatX(Dot3(p1, f1)), p0);  // square to the fingers
    // Swing the fingers onto f1, then twist about them until the palm faces p1.
    const SimdQuaternion swing = SimdQuaternion::FromUnitVectors(f0, f1);
    SimdFloat4 p_swung = TransformVector(swing, p0);
    p_swung = NormalizeSafe3(p_swung - f1 * SplatX(Dot3(p_swung, f1)), p1);
    const SimdQuaternion twist = SimdQuaternion::FromUnitVectors(p_swung, p1);
    const SimdQuaternion turn = twist * swing;  // in model space
    // As a change of the hand's own rotation: conj(M) * turn * M.
    SimdFloat4 position, rotation, scale;
    if (!ToAffine(d->model[size_t(hand)], &position, &rotation, &scale)) return false;
    const SimdQuaternion m = {rotation};
    turn_joint(d->blended, hand, Conjugate(m) * turn * m);
    pose_changed();
    return true;
}

void Animator::grip(int hand, const float target[3], const float fingers[3], const float facing[3]) {
    if (hand < 0 || !turn_hand(hand, fingers, facing)) return;
    // Turned as it will end, the palm sits at a fixed offset from the wrist: the wrist goes to target - offset.
    float center[3], aim[3];
    palm_center(hand, center);
    const auto e = cols(d->model[size_t(hand)]);
    for (int i = 0; i < 3; i++) aim[i] = target[i] - (center[i] - e[size_t(12 + i)]);
    solve(hand, aim, 1);
    turn_hand(hand, fingers, facing);  // bending the arm turned the hand: turn it back (the wrist stays)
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
