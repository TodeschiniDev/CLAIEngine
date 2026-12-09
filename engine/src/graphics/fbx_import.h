// Shared by character_asset.cpp, static_model.cpp and retarget.cpp: opening an FBX (ufbx) in the engine's units and turning
// its transforms into ozz-animation ones. Only these files see ufbx.
#pragma once
#include "ozz/base/maths/transform.h"
#include "ufbx.h"
#include <memory>
#include <stdexcept>
#include <string>

using FbxScene = std::unique_ptr<ufbx_scene, decltype(&ufbx_free_scene)>;

// Meters, Y up, no scaled root: what the engine uses everywhere.
inline FbxScene open_fbx(const std::string& path) {
    ufbx_load_opts o{};
    o.target_axes = ufbx_axes_right_handed_y_up;
    o.target_unit_meters = 1.0f;
    o.space_conversion = UFBX_SPACE_CONVERSION_MODIFY_GEOMETRY;
    ufbx_error e;
    ufbx_scene* s = ufbx_load_file(path.c_str(), &o, &e);
    if (!s) throw std::runtime_error(path + ": " + e.description.data);
    return FbxScene(s, &ufbx_free_scene);
}

inline ozz::math::Transform to_ozz(const ufbx_transform& t) {
    ozz::math::Transform r;
    r.translation = {float(t.translation.x), float(t.translation.y), float(t.translation.z)};
    r.rotation = {float(t.rotation.x), float(t.rotation.y), float(t.rotation.z), float(t.rotation.w)};
    r.scale = {float(t.scale.x), float(t.scale.y), float(t.scale.z)};
    return r;
}

// The skeleton root's transform including the (static) nodes above it: the skeleton lives in file space.
inline ufbx_transform root_local(const ufbx_node* root, const ufbx_transform& local) {
    if (!root->parent) return local;
    const ufbx_matrix l = ufbx_transform_to_matrix(&local), w = ufbx_matrix_mul(&root->parent->node_to_world, &l);
    return ufbx_matrix_to_transform(&w);
}
