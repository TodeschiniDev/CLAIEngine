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

// Next to the last item only when one 'width' wide still fits in the panel; else on the line below (a narrow
// panel never hides a button past its edge). The widths of a button and a radio button with this text.
void next_if_fits(float width);
float button_width(const char* label);
float radio_width(const char* label);
// A slider's label: to its right when both fit, else on its own line above (wrapping) with the slider full
// width. Returns the label to give the slider. And grey text that wraps instead of running past the edge.
std::string fit_label(const char* label);
void note(const char* text);

// The brush's and the road tool's settings (editor_ui_tools.cpp).
void terrain_panel(Editor& e);
void road_panel(Editor& e, std::vector<std::string>& commands);
void patrol_panel(Editor& e, std::vector<std::string>& commands);  // editor_ui_tools.cpp
void tuning_panel(const Editor& e, const World& w, std::vector<std::string>& commands);  // editor_ui_tuning.cpp
// The floating window of the clicked character (its game numbers; a patrol point: its wait too).
void inspect_window(Editor& e, const World& w, std::vector<std::string>& commands);
