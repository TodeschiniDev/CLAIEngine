// What the editor's panel shows: the selected object's numbers (sliders), what to place, the archetype
// numbers that adjust{} can change, undo/redo. Every change goes out as a text command in 'commands'.
#pragma once
#include "editor.h"

void editor_ui(Editor& editor, World& w, std::vector<std::string>& commands);
