#pragma once
#include "scene.h"
#include <array>
#include <string>

// The players' buttons between steps: a fast screen has frames without a step, and what was pressed in one of them
// still counts in the next step.
class PlayerKeys {
public:
    // Puts in 'c' what was pressed since the last step. Returns each player's held command each step: "aim ..."
    // or, while G / LB is held, "toss ..." (right button, LT or B cancels it; let go: c.player[k].thrown).
    // aims: the level has controls{ aim = true }; without it nobody aims, and X (square) is "action".
    std::array<std::string, 2> gather(Controls& c, bool aims);
    View seen;  // the player's own camera, where it aims (not Claude's "look")
    void stepped() { pressed = {}; }
    // Conversation "hold aim on", "hold fire off": the mouse buttons held by Claude.
    std::string hold(const std::string& line);

private:
    std::array<PlayerInput, 2> pressed;
    bool aim = false, fire = false;
    bool tossing[2] = {false, false}, cancelled[2] = {false, false};
    float lift[2] = {0.4f, 0.4f};  // the arc's height, kept between throws
};
