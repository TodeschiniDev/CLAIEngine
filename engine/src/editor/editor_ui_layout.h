// Where the editor's panels sit: docked to the window's edges or loose (even on another monitor), the way
// each person likes. The layout is saved on this computer (not in the game, not in git); named layouts can be
// saved and loaded; "default" puts everything back. Also the panels' size (scale).
#pragma once
#include <string>

// Before ImGui's frame starts: applies a layout or a scale chosen in the last frame.
void layout_before_frame();
// The dock space over the game window (the middle stays the game). Panels that are closed take no room.
void layout_frame();
void layout_menu();  // what the gear on the bar opens: default, saved layouts, the panels' size

constexpr int PANEL_COUNT = 8;
extern const char* const PANEL_NAMES[PANEL_COUNT];  // as docked: "###x", any title before it

std::string panels_by_id(std::string ini);  // a layout saved before the panels' titles could change

// This computer's folder for the editor (layouts, scale): ends with '/' (editor_panel.cpp, which sees SDL).
const char* editor_settings_folder();
