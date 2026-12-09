// The editor inside the game window (Tab): free camera, pick and drag placed objects with the mouse, keys for
// turning, deleting, undo and redo. Everything it changes goes through Edits as a text command. No screen
// library here (the panels are in editor_ui.cpp, the drawing in editor_panel.cpp).
#pragma once
#include "edits.h"
#include "video.h"
#include <string>
#include <vector>

class Editor {
public:
    bool on = false;
    Edits edits;
    std::string selected;         // name of the selected placed object ("" = none)
    std::string place_archetype;  // what "place" puts down (chosen in the panel)
    std::string message;          // last thing that happened, for the panel
    bool center_hit = false;      // the ground under the middle of the screen (where "place" puts things)
    float center[3] = {0, 0, 0};

    // Tab: turns edit mode on or off. The first time, reads what the level loaded from placed.lua.
    void toggle(const World& w);
    // Edit mode, every frame: camera (right button turns, WASD moves, wheel zooms) and mouse (click picks,
    // drag moves on the ground), Q/E turn, Delete deletes, Ctrl+Z/Ctrl+Y. Returns the commands to run.
    std::vector<std::string> input(const World& w, View& view, const Controls& c, float dt, int width, int height);
    // Runs a command. An adjustment is applied to 'w' right away; on reload the caller writes placed.lua
    // and starts the match again.
    EditResult run(const std::string& command, World& w);
    // Markers over the selected object and where a dragged one will land.
    void markers(const World& w, int cube_mesh, std::vector<DrawItem>& scene) const;

private:
    bool loaded = false, dragging = false, drag_hit = false;
    float lift = 1;  // how high the camera's point floats over the ground (Space / Shift)
    float drag_at[3] = {0, 0, 0}, press_x = 0, press_y = 0;
    // First point of the ground on the ray (terrain, or the plane y = 0 without terrain{}).
    static bool ground_hit(const World& w, const float from[3], const float dir[3], float out[3]);
    std::string pick(const World& w, const float from[3], const float dir[3]) const;
};
