// What the editor's panel shows: the selected object's numbers (sliders), what to place, the archetype
// numbers that adjust{} can change, undo/redo. Every change goes out as a text command in 'commands'.
#pragma once
#include "editor.h"

void editor_ui(Editor& editor, World& w, std::vector<std::string>& commands);

// The brush's and the road tool's settings (editor_tool_panels.cpp).
void terrain_panel(Editor& e);
void road_panel(Editor& e, std::vector<std::string>& commands);
