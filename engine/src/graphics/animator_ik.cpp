// Arms reaching and hands holding (inverse kinematics with ozz IKTwoBoneJob), after the clips are blended.
#include "animator_internal.h"
#include "ozz/animation/runtime/ik_two_bone_job.h"
#include "ozz/animation/runtime/local_to_model_job.h"
#include "ozz/base/maths/simd_math.h"
#include <algorithm>
#include <cmath>

using animator_detail::cols;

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

ozz::math::SimdQuaternion local_rotation(const std::vector<ozz::math::SoaTransform>& locals, int joint) {
    const ozz::math::SoaTransform& t = locals[size_t(joint / 4)];
    float x[4], y[4], z[4], w[4];
    ozz::math::StorePtrU(t.rotation.x, x), ozz::math::StorePtrU(t.rotation.y, y);
    ozz::math::StorePtrU(t.rotation.z, z), ozz::math::StorePtrU(t.rotation.w, w);
    const int k = joint % 4;
    return {ozz::math::simd_float4::Load(x[k], y[k], z[k], w[k])};
}

void set_local_rotation(std::vector<ozz::math::SoaTransform>& locals, int joint, const ozz::math::SimdQuaternion& q) {
    ozz::math::SoaTransform& t = locals[size_t(joint / 4)];
    ozz::math::SimdFloat4 aos[4];
    ozz::math::Transpose4x4(&t.rotation.x, aos);
    aos[joint % 4] = q.xyzw;
    ozz::math::Transpose4x4(aos, &t.rotation.x);
}

ozz::math::SimdFloat4 local_translation(const std::vector<ozz::math::SoaTransform>& locals, int joint) {
    const ozz::math::SoaTransform& t = locals[size_t(joint / 4)];
    float x[4], y[4], z[4];
    ozz::math::StorePtrU(t.translation.x, x), ozz::math::StorePtrU(t.translation.y, y);
    ozz::math::StorePtrU(t.translation.z, z);
    const int k = joint % 4;
    return ozz::math::simd_float4::Load(x[k], y[k], z[k], 0);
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

// Sets the joint's rotation in model space (its position stays).
void Animator::set_rotation(int joint, const float want[4]) {
    ozz::math::SimdFloat4 position, rotation, scale;
    if (!ozz::math::ToAffine(d->model[size_t(joint)], &position, &rotation, &scale)) return;
    const ozz::math::SimdQuaternion q = {ozz::math::simd_float4::LoadPtrU(want)};
    turn_joint(d->blended, joint, ozz::math::Conjugate(ozz::math::SimdQuaternion{rotation}) * q);
    pose_changed();
}

// The upper body turned as in its own clip, not as the hips under it: a torso made upright stays so over a
// crouch made leaning to hold a rifle.
void Animator::keep_upright() {
    std::vector<ozz::math::Float4x4> own(d->model.size());
    ozz::animation::LocalToModelJob ltm;
    ltm.skeleton = d->c.skeleton.get(), ltm.input = ozz::make_span(d->upper.local), ltm.output = ozz::make_span(own);
    if (!ltm.Run()) return;
    for (int k = 0; k < (d->upper_root[1] == d->upper_root[0] ? 1 : 2); k++) {
        const int j = d->upper_root[k];
        ozz::math::SimdFloat4 at, as_made, scale;
        if (j < 0 || !ozz::math::ToAffine(own[size_t(j)], &at, &as_made, &scale)) continue;
        float now[4], want[4];
        rotation(j, now);
        ozz::math::SimdQuaternion from{ozz::math::simd_float4::LoadPtrU(now)}, to{as_made};
        if (ozz::math::GetX(ozz::math::Dot4(from.xyzw, to.xyzw)) < 0) to.xyzw = -to.xyzw;
        ozz::math::StorePtrU(ozz::math::Normalize4(ozz::math::Lerp(from.xyzw, to.xyzw, ozz::math::simd_float4::Load1(d->upper.weight))), want);
        set_rotation(j, want);
    }
}

void Animator::rotation(int joint, float out[4]) const {
    ozz::math::SimdFloat4 position, rotation, scale;
    out[0] = out[1] = out[2] = 0, out[3] = 1;
    if (ozz::math::ToAffine(d->model[size_t(joint)], &position, &rotation, &scale)) ozz::math::StorePtrU(rotation, out);
}

void Animator::lean(int end, const float target[3], const float turn[4]) {
    using namespace ozz::math;
    const auto parents = d->c.skeleton->joint_parents();
    const SimdFloat4 goal = simd_float4::Load(target[0], target[1], target[2], 1);
    std::vector<int> chain;  // from the lowest to the neck
    for (int j = parents[size_t(end)]; j >= 0 && chain.size() < 4; j = parents[size_t(j)]) chain.insert(chain.begin(), j);
    for (int pass = 0; pass < 2; pass++)
        for (size_t k = 0; k < chain.size(); k++) {
            // Each joint does its share of what is left.
            const SimdFloat4 at = d->model[size_t(chain[k])].cols[3], now = d->model[size_t(end)].cols[3];
            const SimdFloat4 step = now + (goal - now) * simd_float4::Load1(1 / float(chain.size() - k));
            const SimdFloat4 from = now - at, to = step - at;
            if (GetX(Length3(from)) < 0.05f || GetX(Length3(to)) < 0.05f) continue;
            const SimdQuaternion q = SimdQuaternion::FromVectors(from, to);
            float was[4], want[4];
            rotation(chain[k], was);
            StorePtrU((q * SimdQuaternion{simd_float4::LoadPtrU(was)}).xyzw, want);
            set_rotation(chain[k], want);
        }
    set_rotation(end, turn);
}

void Animator::grip(int hand, const float target[3], const std::array<float, 16>& turn) {
    using namespace ozz::math;
    const auto parents = d->c.skeleton->joint_parents();
    float center[3];
    if (hand < 0 || parents[size_t(hand)] < 0 || !palm_center(hand, center)) return;
    const int forearm = parents[size_t(hand)];
    // The angle the clip gives the hand (a natural grip), turned by 'turn': kept while the arm bends.
    const Float4x4 turn_m = {{simd_float4::LoadPtrU(&turn[0]), simd_float4::LoadPtrU(&turn[4]),
                              simd_float4::LoadPtrU(&turn[8]), simd_float4::LoadPtrU(&turn[12])}};
    SimdFloat4 t, turn_q, hand_q, s;
    if (!ToAffine(turn_m, &t, &turn_q, &s) || !ToAffine(d->model[size_t(hand)], &t, &hand_q, &s)) return;
    float want[4];
    StorePtrU((SimdQuaternion{turn_q} * SimdQuaternion{hand_q}).xyzw, want);
    const SimdQuaternion before = local_rotation(d->blended, hand);
    set_rotation(hand, want);
    // Turned as it will end, the palm sits at a fixed offset from the wrist: the wrist goes to target - offset.
    palm_center(hand, center);
    const auto e = cols(d->model[size_t(hand)]);
    float aim[3];
    for (int i = 0; i < 3; i++) aim[i] = target[i] - (center[i] - e[size_t(12 + i)]);
    solve(hand, aim, 1);
    set_rotation(hand, want);  // bending the arm turned the hand: turn it back (the wrist stays)
    // A real forearm shares the wrist's twist: half of the new twist goes to the forearm, so the skin does not
    // wring at the wrist. The hand ends turned the same.
    const SimdQuaternion after = local_rotation(d->blended, hand);
    const SimdQuaternion extra = after * Conjugate(before);  // in the forearm's space
    const SimdFloat4 axis = NormalizeSafe3(local_translation(d->blended, hand), simd_float4::zero());
    const SimdFloat4 along = axis * SplatX(Dot3(extra.xyzw, axis));
    SimdFloat4 twist = SetW(along, extra.xyzw);
    if (GetX(Length4(twist)) < 1e-4f) return;
    twist = Normalize4(twist);
    if (GetW(twist) < 0) twist = -twist;
    const SimdQuaternion half = {Normalize4(twist + simd_float4::w_axis())};
    turn_joint(d->blended, forearm, half);
    set_local_rotation(d->blended, hand, Conjugate(half) * after);
    pose_changed();
}
