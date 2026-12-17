// The editor's own texts, changed by the owner in place (his idea, 17/12/2026): Ctrl+click on one opens a box to write
// another. Kept in <game>/planning/texts.txt ("= original", "> his"); Claude moves them into the code from time to time.
// Panels write through ui::button, ui::text...: they show his text and know it is under the mouse.
#pragma once
#include <string>

namespace words {
void open(const std::string& file);
void refresh();  // the file changed outside (cheap when not)
// What to show for this text: his, or the same. An icon in front and "##id" at the end stay.
std::string say(const std::string& text);
std::string label(const std::string& text);  // the same, for a button or a field: its identity does not change with the text
void said(const std::string& text);          // the last item shows this text (or has it as its tip)
bool click();                                // Ctrl+click now: true = it was on a text, the box opens (the panels do not get the click)
void ask(const std::string& text);           // opens the box for this text
void change(const std::string& text, const std::string& his);  // "" or the same = back to the original
void frame();                                // once per frame, after the panels: the outline with Ctrl held, the box
}  // namespace words

namespace ui {
bool button(const std::string& text);
bool small_button(const std::string& text);
bool checkbox(const std::string& text, bool* on);
bool radio(const std::string& text, bool on);
bool menu(const std::string& text, const char* key = nullptr);
bool header(const std::string& text);
void separator(const std::string& text);
void text(const std::string& text);
void tip(const std::string& text);  // of the last item
bool begin(const std::string& title, const std::string& id, bool* open = nullptr);  // a panel: its title can be changed too
}  // namespace ui
