// The editor's panels: a bar of icons on top, and panels that show only when they are of use (the tool in hand,
// what is chosen) or when their icon is on. Every change goes out as a text command in 'commands'.
#pragma once
#include "editor.h"
#include "thumbnails.h"

void editor_ui(Editor& editor, World& w, Thumbnails& thumbs, std::vector<std::string>& commands);

using Tool = Editor::Tool;
// The top bar (editor_ui_bar.cpp), the help window and the last message, shown for a moment at the bottom.
void top_bar(Editor& e, const World& w, std::vector<std::string>& commands);
void help_window(Editor& e);
void heights_legend();
void message_now(const Editor& e);

// The Pecas panel: pictures of the pieces by group, with search (editor_ui_pieces.cpp).
void pieces_panel(Editor& e, Thumbnails& thumbs);
std::string piece_name(const std::string& archetype);  // "city/SM_Wall_Ext" -> "Wall Ext"
// The Objetos panel and the gizmo's lines over the game (editor_ui_objects.cpp). width, height: the game's picture.
void objects_panel(Editor& e, std::vector<std::string>& commands);
void gizmo_draw(const Editor& e, int width, int height);

// A square button with only an icon; 'tip' shows with the mouse over it; on = yellow.
bool icon_button(const char* icon, const char* tip, bool on = false, bool enabled = true);
// A small "?" that tells more with the mouse over it or a click, so the panels stay free of explanations.
void help_mark(const char* text);
// Next to the last item only when one 'width' wide still fits in the panel; else on the line below (a narrow
// panel never hides a button past its edge). The widths of a button and a radio button with this text.
void next_if_fits(float width);
float radio_width(const char* label);
// A slider's label: to its right when both fit, else on its own line above (wrapping) with the slider full
// width. Returns the label to give the slider. And grey text that wraps instead of running past the edge.
std::string fit_label(const char* label);
void note(const char* text);

// Numbers of the chosen piece and of the models (editor_ui_numbers.cpp).
void selected_panel(Editor& e, const World& w, std::vector<std::string>& commands);
// Several pieces at once or a building, a piece of a building, and the saved versions (editor_ui_groups.cpp).
void building_panel(Editor& e, const World& w, std::vector<std::string>& commands);
void piece_of_building(Editor& e, const Placement& p, std::vector<std::string>& commands);
void versions_menu(const World& w, std::vector<std::string>& commands);
void maps_menu(const Editor& e, const World& w, std::vector<std::string>& commands);  // editor_ui_maps.cpp: open a map, its bases
void models_panel(World& w, std::vector<std::string>& commands);
// The brush's, the road tool's and the patrol tool's settings (editor_ui_tools.cpp).
void terrain_panel(Editor& e);
void road_panel(Editor& e, std::vector<std::string>& commands);
void patrol_panel(Editor& e, std::vector<std::string>& commands);
void invade_panel(Editor& e);
void paint_panel(Editor& e);
void fence_panel(Editor& e, std::vector<std::string>& commands);
// The game's numbers (tunable{}) and the last seconds played (editor_ui_tuning.cpp).
void tuning_panel(const Editor& e, const World& w, std::vector<std::string>& commands);
void time_panel(const Editor::TimeBar& t, std::vector<std::string>& commands);
// The floating window of the clicked character (its game numbers; a patrol point: its wait too).
// The owner's next steps and notes (editor_ui_notebook.cpp).
void steps_panel(Notebook& n, Thumbnails& thumbs);
void notes_panel(Notebook& n, Thumbnails& thumbs);
void ideas_panel(Notebook& n, Thumbnails& thumbs);  // his own: never sent to Claude
void inspect_window(Editor& e, const World& w, std::vector<std::string>& commands);
