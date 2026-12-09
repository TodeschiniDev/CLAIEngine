#pragma once
#include "image.h"
#include "meshes.h"
#include "ozz/base/memory/unique_ptr.h"
#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace ozz::animation {
class Skeleton;
class Animation;
}  // namespace ozz::animation

// Animated character read from an FBX (ufbx) and turned into ozz-animation data. Presentation only.
// Units: meters, Y up (converted on load). The model's base sits at y = 0.
struct CharacterAsset {
    ozz::unique_ptr<ozz::animation::Skeleton> skeleton;
    std::vector<SkinnedVertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<int> skin_joint;                 // skin bone -> skeleton joint
    std::vector<std::array<float, 16>> inverse_bind;  // skin bone: mesh space -> bone space (columns)
    std::map<std::string, ozz::unique_ptr<ozz::animation::Animation>> clips;
    std::map<std::string, float> clip_speed;  // how fast the clip walks (model units per second; 0 = in place)
    float height = 0;                            // meters, from the mesh at rest
    Image colors;  // materials without a texture: one pixel per color (empty when all have textures)
    CharacterAsset();
    ~CharacterAsset();
    CharacterAsset(CharacterAsset&&) noexcept;
};

// Reads the skinned model (mesh, skin and skeleton). Error: exception that explains.
CharacterAsset load_character(const std::string& fbx_path);
// Reads an animation into 'clip': an FBX of the same skeleton (matched by bone name) or of another humanoid
// rig (Mixamo clip on a Tripo/Unity model: matched by role, rest poses aligned; see retarget.h). The forward motion
// of the hips is removed (in place): the physics moves the character, the animation only moves the body.
void load_clip(CharacterAsset& c, const std::string& clip, const std::string& fbx_path);
// Static model (weapon, prop) from an FBX. Colors: sampled from 'palette' (an image) at each vertex's
// texture coordinate when given, otherwise the material color.
Mesh load_fbx_static(const std::string& fbx_path, const std::string& palette = "");
