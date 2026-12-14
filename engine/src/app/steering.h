#pragma once
#include "video.h"
#include "world.h"

// The pad's sticks with the level's dead zones: c.player[1].stick (walking), c.turn and c.look (camera).
void read_sticks(Controls& c, const World& w);
// One stick: still inside the round dead zone, then growing from 0 (no jump) to 1 a little before the end of its way.
void shape_stick(const float raw[2], float dead, float curve, float out[2]);
// How much the view turns this frame (radians: right, down), each device with its own numbers. aimed: 0 to 1.
struct Turned {
    float right = 0, down = 0;
};
Turned turned(const Controls& c, const World& w, float dt, float aimed);
