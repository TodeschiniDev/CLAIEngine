// The editor inside the game window (Tab): free camera, pick and drag placed objects with the mouse, keys for
// turning, deleting, undo and redo. Everything it changes goes through Edits as a text command. No screen
// library here (the panels are in editor_ui.cpp, the drawing in editor_panel.cpp).
#pragma once
#include "edits.h"
#include "video.h"
#include <functional>
#include <string>
#include <vector>

class Editor {
public:
    bool on = false;
    Edits edits;
    std::string selected;         // name of the selected placed object ("" = none)
    std::string place_archetype;  // what "place" puts down (chosen in the panel)
    std::string message;          // last thing that happened, for the panel
    bool center_hit = false;      // the ground under the middle of the screen
    float center[3] = {0, 0, 0};
    bool click_places = false;    // a click on the ground (not on an object) places 'place_archetype' there
    // Half sides of the archetype's model (its scale included), for the collision box; false = not known
    // (no model file): a cube. Set by the window (the models are in the drawing side).
    std::function<bool(const std::string& archetype, float half[3])> measure;
    std::string assets;                  // the owner's assets folder (where the kits' pieces are)
    std::vector<std::string> catalog;    // what can be placed: still archetypes and kit pieces ("city/SM_Door")

    // Tab: turns edit mode on or off. The first time, reads what the level loaded from placed.lua; each time,
    // lists what can be placed (the kits' folders may have new pieces).
    void toggle(const World& w);
    // Edit mode, every frame: flying camera (right button aims, W goes where it aims, Space/Shift up/down) and
    // mouse (click picks, or places with click_places; drag moves on the ground), Q/E turn, Delete deletes,
    // Ctrl+D copies, Ctrl+Z/Ctrl+Y. Returns the commands to run.
    std::vector<std::string> input(const World& w, View& view, const Controls& c, float dt, int width, int height);
    // Runs a command and applies it to the running world (objects and archetype numbers; no restart). The
    // caller writes placed.lua, and starts the match again only when the result asks (restart).
    EditResult run(const std::string& command, World& w);
    // "place <archetype> x y z 0 <box>" with the box of the model when it is known.
    std::string place_command(float x, float y, float z) const;
    // Markers over the selected object and where a dragged one will land.
    void markers(const World& w, int cube_mesh, std::vector<DrawItem>& scene) const;

private:
    bool loaded = false, dragging = false, drag_hit = false;
    float drag_at[3] = {0, 0, 0}, press_x = 0, press_y = 0;
    // First point of the ground on the ray (terrain, or the plane y = 0 without terrain{}).
    static bool ground_hit(const World& w, const float from[3], const float dir[3], float out[3]);
    std::string pick(const World& w, const float from[3], const float dir[3]) const;
};
