#pragma once
#include "world.h"
#include <vector>

// Makes a recipe's sound (samples -1..1, mono). No device needed: testable alone.
constexpr int SAMPLE_RATE = 48000;  // amostras por segundo
std::vector<float> synthesize(const SoundRecipe& r, int rate = SAMPLE_RATE);
double rms(const std::vector<float>& a);  // root mean square (for tests)
