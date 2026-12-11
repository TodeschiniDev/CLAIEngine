// Retargeting between humanoid skeletons: matches bones by role (hips, left upper arm...), aligns the rest
// poses by bone direction, then copies the source's world turns onto the target, frame by frame.
#include "retarget.h"
#include "humanoid.h"
#include "ozz/animation/runtime/skeleton_utils.h"
#include <cmath>
#include <map>
#include <vector>

namespace {

using namespace ozz::math;

struct Pose {
    Quaternion r = Quaternion::identity();
    Float3 p = Float3::zero();
};

Pose operator*(const Pose& a, const Transform& t) { return {Normalize(a.r * t.rotation), a.p + TransformVector(a.r, t.translation)}; }

Pose from_matrix(const ufbx_matrix& m) {
    const Transform t = to_ozz(ufbx_matrix_to_transform(&m));
    return {Normalize(t.rotation), t.translation};
}

// Source bone in the world at 'time' (the nodes above the skeleton do not move).
Pose world_at(const ufbx_anim* anim, const ufbx_node* n, double time, std::map<const ufbx_node*, Pose>& memo) {
    auto it = memo.find(n);
    if (it != memo.end()) return it->second;
    const Transform local = to_ozz(ufbx_evaluate_transform(anim, n, time));
    Pose parent;
    if (n->parent && n->parent->bone) parent = world_at(anim, n->parent, time, memo);
    else if (n->parent) parent = from_matrix(n->parent->node_to_world);
    return memo[n] = parent * local;
}

bool spine_chain(const std::string& h) { return h == "spine" || h == "chest" || h == "upperchest" || h == "neck" || h == "head"; }

}  // namespace

bool retarget(const ufbx_scene* source, const ufbx_anim* anim, double begin, double duration, int frames,
              const ozz::animation::Skeleton& target, ozz::animation::offline::RawAnimation& raw, float& travel) {
    travel = 0;
    std::map<std::string, const ufbx_node*> by_role;
    for (size_t i = 0; i < source->nodes.count; i++)
        if (source->nodes.data[i]->bone) by_role.emplace(humanoid_name(source->nodes.data[i]->name.data), source->nodes.data[i]);
    const int n = target.num_joints();
    const auto parents = target.joint_parents();
    const auto names = target.joint_names();
    std::vector<Transform> rest(static_cast<size_t>(n));
    std::vector<const ufbx_node*> src(static_cast<size_t>(n), nullptr);
    std::vector<std::string> role(static_cast<size_t>(n));
    int hips = -1;
    for (int j = 0; j < n; j++) {
        rest[size_t(j)] = ozz::animation::GetJointRestPoseLocalSpace(target, j);
        role[size_t(j)] = humanoid_name(names[size_t(j)]);
        auto it = by_role.find(role[size_t(j)]);
        if (it != by_role.end()) src[size_t(j)] = it->second;
        if (role[size_t(j)] == "hips" && src[size_t(j)]) hips = j;
    }
    if (hips < 0) return false;

    // Rest poses: target (in its file) and source (the clip file's own pose, Mixamo: T-pose).
    const size_t count = static_cast<size_t>(n);
    std::vector<Pose> target_rest(count), aligned(count), source_rest(count);
    for (int j = 0; j < n; j++) {
        const int p = parents[size_t(j)];
        target_rest[size_t(j)] = (p < 0 ? Pose{} : target_rest[size_t(p)]) * rest[size_t(j)];
        if (src[size_t(j)]) source_rest[size_t(j)] = from_matrix(src[size_t(j)]->node_to_world);
    }
    // Aligned target rest: each matched bone turned to point to its child like the source's does.
    for (int j = 0; j < n; j++) {
        const int p = parents[size_t(j)];
        Quaternion a = Normalize((p < 0 ? Quaternion::identity() : aligned[size_t(p)].r) * rest[size_t(j)].rotation);
        int child = -1;
        for (int k = j + 1; k < n && src[size_t(j)]; k++)
            if (parents[size_t(k)] == j && src[size_t(k)] && (child < 0 || spine_chain(role[size_t(k)]))) child = k;
        if (child >= 0) {
            const Float3 to_child = TransformVector(a, rest[size_t(child)].translation);
            const Float3 source_dir = source_rest[size_t(child)].p - source_rest[size_t(j)].p;
            if (Length(to_child) > 1e-5f && Length(source_dir) > 1e-5f)
                a = Normalize(Quaternion::FromVectors(Normalize(to_child), Normalize(source_dir)) * a);
        }
        aligned[size_t(j)].r = a;
    }
    const float height = source_rest[size_t(hips)].p.y > 1e-3f ? target_rest[size_t(hips)].p.y / source_rest[size_t(hips)].p.y : 1;

    raw.tracks.resize(size_t(n));
    std::vector<Pose> now(count);
    Float3 start = Float3::zero();
    for (int f = 0; f < frames; f++) {
        const double t = std::min(duration, duration * f / (frames - 1));
        std::map<const ufbx_node*, Pose> memo;
        for (int j = 0; j < n; j++) {
            const int p = parents[size_t(j)];
            const Pose up = p < 0 ? Pose{} : now[size_t(p)];
            Transform local = rest[size_t(j)];
            Pose s;
            if (src[size_t(j)]) {
                s = world_at(anim, src[size_t(j)], begin + t, memo);
                const Quaternion turned = Normalize(s.r * Conjugate(source_rest[size_t(j)].r) * aligned[size_t(j)].r);
                local.rotation = Normalize(Conjugate(up.r) * turned);
            }
            if (j == hips) {
                Float3 at = (s.p - source_rest[size_t(j)].p) * height + target_rest[size_t(j)].p;
                if (f == 0) start = at;
                if (f == frames - 1) travel = std::sqrt((at.x - start.x) * (at.x - start.x) + (at.z - start.z) * (at.z - start.z));
                // In place over the body (the rest pose's spot), not where the clip began: a clip that starts
                // with the hips 1.4 m back (a run-up) would be drawn 1.4 m off the body. The physics moves the body.
                at.x = target_rest[size_t(j)].p.x, at.z = target_rest[size_t(j)].p.z;
                local.translation = TransformVector(Conjugate(up.r), at - up.p);
            }
            now[size_t(j)] = up * local;
            auto& track = raw.tracks[size_t(j)];
            track.translations.push_back({float(t), local.translation});
            track.rotations.push_back({float(t), local.rotation});
            track.scales.push_back({float(t), local.scale});
        }
    }
    return true;
}
