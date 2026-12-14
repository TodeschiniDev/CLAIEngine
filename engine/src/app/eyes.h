#pragma once
#include "camera_rig.h"
#include "player_keys.h"

// Claude's questions about what the window draws, and the hands on its camera and trigger: limbs, inside, camera,
// look, hold. "" = not one of them.
struct Eyes {
    Game& game;
    View& view;
    CameraRig& rig;
    Drawer& drawer;
    PlayerKeys& keys;
    std::optional<Look>& look;
};
std::string eyes_answer(const std::string& line, const Eyes& e, int width, int height);
