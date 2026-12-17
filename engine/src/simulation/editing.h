// adjust{}: archetype numbers that only change the picture (written by the editor in game/placed.lua).
// Placement and Adjustment (what placed.lua holds) are in world.h.
#pragma once
#include "world.h"
#include <string>
#include <vector>

// Makes sure 'name' is an archetype: one of the level, or a kit piece ("kit/piece", made now). False: neither.
bool ensure_archetype(World& w, const std::string& name);
// The archetype a kit piece ("city/SM_Door") would get, without putting it in the world. False: not a kit piece.
bool kit_archetype(const World& w, const std::string& name, Archetype& a);

// The model's triangles of an archetype, from folder/collision/<archetype>.col (read once); null = none (a box).
const CollisionMesh* collision_for(World& w, const std::string& archetype);
// Where that file is.
// The file of use("name"): the map's own (map_folder), else the game's.
std::string used_file(const World& w, const std::string& name);
std::string collision_path(const std::string& game_folder, const std::string& archetype);

// The still object of a place{}: a box standing on (x, y, z), turned by yaw, the archetype's model on it; it
// collides with the model's triangles when there is a collision file (collision_for).
Object placed_object(World& w, const Placement& p);
// A building's connection point (cables{ point }): kept in placed, not made in the world (the power line puts a box there).
inline bool power_point(const World& w, const Placement& p) { return !w.cables.point.empty() && p.archetype == w.cables.point; }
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
