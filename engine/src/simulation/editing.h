// adjust{}: archetype numbers that only change the picture (written by the editor in game/placed.lua).
// Placement and Adjustment (what placed.lua holds) are in world.h.
#pragma once
#include "world.h"
#include <string>
#include <vector>

// The still object of a place{}: a box standing on (x, y, z), turned by yaw, the archetype's model on it.
Object placed_object(const Placement& p);
// Brings the running world in line with 'next' (the editor changed placements): takes out the objects that
// changed or went away and makes the new ones. No restart: everything else stays as it is.
void apply_placements(World& w, const std::vector<Placement>& next);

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
