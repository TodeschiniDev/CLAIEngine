// The window's side of invading a base (invasion.h): menus to choose a map, one of its bases (base_slots.h) and an entry, the
// match started again on that map with "invade <n>", no editor, the recording kept when it ends.
#pragma once
#include "commands.h"
#include "menu.h"
#include <string>

struct InvasionPlay {
    std::string map;  // the invaded map
    int entry = 0;    // 0 = not invading
    bool kept = false;  // this match's recording is saved
    bool on() const { return entry > 0; }
    std::string base;   // which of its bases (base_slots.h)
    std::string map_or(const std::string& normal) const { return on() ? map : normal; }
    std::string base_or() const { return on() ? base : ""; }  // "" = the one the map opens with
    // A menu action of invading ("invade_pick", "invade_map <map>", "invade_base <map> <base>", "invade <map> <n> <base>",
    // "invade_off"): false = not one.
    // again: start the match again (now invading, or not any more).
    bool act(const std::string& action, Menus& menus, const std::string& folder, bool& again);
    void begin(Game& j);  // a match just loaded: the invasion starts from its entry
    // The match ended: its recording in <folder>/recordings/invasao_<map>_<date>.txt (once); what to tell. "" = not invading.
    std::string keep(const Game& j, const std::string& folder);
};
