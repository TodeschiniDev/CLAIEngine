#pragma once
#include "model.h"
#include "video.h"
#include "world.h"
#include <cstdint>
#include <vector>

// The models of fence{} (fence_look{}) in place of its blocks, which stay as the collision. 'scene' still has one item per
// object first. Without the model's file the blocks stay.
void add_fence_skins(Video& video, const World& w, ModelCache& models, const std::vector<uint32_t>& cut, std::vector<DrawItem>& scene);
