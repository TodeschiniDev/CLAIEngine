// Invading the map's base (plano-bases.md step 2): the match starts with the engine input "invade <n>" (player -1, so a
// replay repeats it): the player stands at entry n of the base, outside, and the test switches stay off for the whole match.
// The game's Lua (game.invading, game.border_left) says what winning is.
#pragma once
#include "world.h"

// Puts the player at entry n (1 = first) of w.base, on the ground; state.invading = n, switches all off. Wrong n: ignored.
void start_invasion(World& w, int n);
// Meters from x, z to the base's border while inside it (0 = on it or out of it); -1 = the base has no border.
double border_left(const BaseLot& b, double x, double z);
