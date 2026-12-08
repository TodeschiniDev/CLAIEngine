// Animations made for another humanoid skeleton (like Unity's "Humanoid"): a Mixamo clip on a Tripo/Unity
// rig and back. Internal to character_asset.cpp.
#pragma once
#include "fbx_import.h"
#include "ozz/animation/offline/raw_animation.h"
#include "ozz/animation/runtime/skeleton.h"

// One track per joint of 'target', sampled 'frames' times from the source clip. The rest poses may differ
// (T-pose versus A-pose): each bone is first turned to point like the source's, then follows the source's
// turns. The hips' motion is scaled by the hips height; forward motion removed (in place).
// 'travel': how far the hips went sideways from the first to the last frame (target units), before
// it was removed. False = the skeletons share no hips (not a humanoid pair).
bool retarget(const ufbx_scene* source, const ufbx_anim* anim, double begin, double duration, int frames,
              const ozz::animation::Skeleton& target, ozz::animation::offline::RawAnimation& raw, float& travel);
