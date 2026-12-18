// Patrols: a route of points drawn in the editor (game/patrols/<name>.patrol), each with one soldier that
// starts on its first point. The soldier is a character whose behavior (Lua) walks the route, looks and
// listens; the engine only keeps the routes, makes the soldiers and answers "how much does it see?".
#pragma once
#include <string>
#include <vector>

struct PatrolPoint {
    double x = 0, z = 0;
    double wait = 0;  // seconds standing there (looking around) before going on
    bool operator==(const PatrolPoint&) const = default;
};

struct Patrol {
    std::string name;  // also the soldier's name
    std::vector<PatrolPoint> points;
    std::string grade = "C";  // the soldier's: C, B or A (plano-bases.md); line "grade B" in the file
    bool operator==(const Patrol&) const = default;
};

// patrols { archetype = "soldier", behavior = "soldier", height = 1.8, radius = 0.3 } in the level: what each
// patrol's soldier is. Without it, the routes are kept but nobody walks them.
struct PatrolSoldier {
    bool defined = false;
    std::string archetype, behavior;
    double height = 1.8, radius = 0.3;
};

std::string patrol_path(const std::string& name);  // "patrols/<name>.patrol"
std::string write_patrol(const Patrol& p);
std::string read_patrol(const std::string& text, Patrol& out);  // "" = read; otherwise what is wrong

struct World;
// Makes the soldier of every patrol that has none, and takes away soldiers whose patrol is gone. At loading,
// and after the editor changes the routes (no restart).
void sync_patrol_soldiers(World& w);
// How much of 'target' the eye of 'self' sees (0 to 1: head and chest, half each): inside 'range' meters and
// 'angle' degrees each side of the direction (dir_x, dir_z), nothing in between (walls, ground, pieces).
double sight(const World& w, size_t self, size_t target, double range, double angle, double dir_x, double dir_z, double stature = 1);
