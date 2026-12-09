// Where the editor's panels sit: docked to the window's edges or loose (even on another monitor), the way
// each person likes. The layout is saved on this computer (not in the game, not in git); named layouts can be
// saved and loaded; "default" puts everything back. Also the panels' size (scale).
#pragma once

// Before ImGui's frame starts: applies a layout or a scale chosen in the last frame.
void layout_before_frame();
// The dock space over the game window (the middle stays the game) and the top menu (Janelas, Layout).
// 'shown' = which panels are open, in the order of PANEL_NAMES.
void layout_frame(bool shown[]);

constexpr int PANEL_COUNT = 6;
extern const char* const PANEL_NAMES[PANEL_COUNT];  // Ferramentas, Peças, Propriedades, Arquétipos, Ajuda, Objetos

// This computer's folder for the editor (layouts, scale): ends with '/' (editor_panel.cpp, which sees SDL).
const char* editor_settings_folder();
