// Bumps: a character (capsule) running into a curb or a step meets it with its round bottom, and the contact
// throws it up (6 m/s into a 15 cm curb: 2.6 m/s up, a 34 cm hop that looks like a jump). After the physics
// step, the upward speed the contacts added is held to MAX_BUMP per step: the character rides over the step
// instead of hopping. A jump (the script's impulse) comes before the step and is not touched; up a hill the
// speed still builds up, a little each step.
#pragma once
#include <cstdint>
#include <utility>
#include <vector>

struct World;

constexpr double MAX_BUMP = 0.5;  // m/s per step (30 m/s^2)

// Right before the physics step: each movable character's body and its upward speed.
std::vector<std::pair<uint32_t, double>> rising_before(const World& m);
// Right after it: takes away what the contacts added above MAX_BUMP.
void calm_bumps(World& m, const std::vector<std::pair<uint32_t, double>>& before);

// Safety net: a character more than FELL_BELOW under the terrain (it went through the ground somehow) is put
// back standing on it, at the same x and z. Without terrain{}: nothing.
constexpr double FELL_BELOW = 5;
void catch_fallen(World& m);
// A land closed by hills (terrain{ edge = "hills" }): nobody past 0.95 of half its side (put back at the line).
void keep_inside(World& m);
