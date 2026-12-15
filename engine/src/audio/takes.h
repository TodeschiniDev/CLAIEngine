#pragma once
#include "world.h"
#include <functional>
#include <string>
#include <vector>

// The ways a sound can sound (mono, SAMPLE_RATE): a recorded one has one per file of its folder; a made-up one,
// one. 'read' gives a file's samples (empty when it failed: 'problems' gets why, once per sound).
using SoundReader = std::function<const std::vector<float>&(const std::string& path)>;
std::vector<std::vector<float>> make_takes(const SoundRecipe& r, const std::string& assets, const SoundReader& read,
                                           std::string& problems);
