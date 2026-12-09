// What the editor's panel shows: the selected object's numbers (sliders), what to place, the archetype
// numbers that adjust{} can change, undo/redo. Every change goes out as a text command in 'commands'.
#pragma once
#include "editor.h"
#include "thumbnails.h"

void editor_ui(Editor& editor, World& w, Thumbnails& thumbs, std::vector<std::string>& commands);

// The Pecas panel: pictures of the pieces by group, with search (editor_ui_pieces.cpp).
void pieces_panel(Editor& e, Thumbnails& thumbs, std::vector<std::string>& commands);
// The Objetos panel and the gizmo's lines over the game (editor_ui_objects.cpp). width, height: the game's picture.
void objects_panel(Editor& e, std::vector<std::string>& commands);
void gizmo_draw(const Editor& e, int width, int height);

// The brush's and the road tool's settings (editor_ui_tools.cpp).
void terrain_panel(Editor& e);
void road_panel(Editor& e, std::vector<std::string>& commands);
