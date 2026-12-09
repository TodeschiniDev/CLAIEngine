// adjust{}: archetype numbers that only change the picture (written by the editor in game/placed.lua).
// Placement and Adjustment (what placed.lua holds) are in world.h.
#pragma once
#include "world.h"
#include <string>
#include <vector>

// Fields that adjust{} can change, and how many numbers each takes.
struct AdjustableField {
    const char* name;
    int count;
};
const std::vector<AdjustableField>& adjustable_fields();
// Applies one adjustment. "" = done; otherwise what is wrong (unknown field, wrong count).
std::string adjust_archetype(Archetype& a, const std::string& field, const std::vector<double>& values);
// Current numbers of a field ({} if unknown).
std::vector<double> archetype_numbers(const Archetype& a, const std::string& field);
