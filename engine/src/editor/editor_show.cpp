// The editor by conversation, to see it without a hand on the mouse: "tool pick|place|brush|road|patrol|paint|fence",
// "hand <piece>", "choose <piece, @Building or *>", "frame" (as F), "contours" (as L), "panel objects|tuning|time|models|help|versions", "word <text>", "point <x> <y> [click|ctrl|bring]" (ctrl = Ctrl+click, bring = M; parts of the window, 0 to 1), "settle" (as B) and
// "point off". Nothing here changes the map (a click does, as the mouse's).
#include "editor.h"
#include "editor_ui_words.h"
#include <sstream>

void Editor::use_tool(Tool t) {
    road_tool = t == Tool::road, patrol_tool = t == Tool::patrol, paint_tool = t == Tool::paint, fence_tool = t == Tool::fence, invade_tool = t == Tool::invade, click_places = t == Tool::place, player_pick = false;
    if (t != Tool::brush) brush = none;
    else if (brush == none) brush = raise;
}

Editor::Tool Editor::tool() const {
    return invade_tool ? Tool::invade : fence_tool ? Tool::fence : paint_tool ? Tool::paint : patrol_tool ? Tool::patrol : road_tool ? Tool::road : brush != none ? Tool::brush : click_places ? Tool::place : Tool::pick;
}

// "" = not one of these commands.
std::string Editor::show_command(const std::string& command) {
    std::istringstream in(command);
    std::string verb, what;
    in >> verb >> what;
    if (verb == "tool") {
        static const char* const NAMES[] = {"pick", "place", "brush", "road", "patrol", "paint", "fence", "invade"};
        for (int i = 0; i < 8; i++)
            if (what == NAMES[i]) return use_tool(Tool(i)), "ferramenta: " + what;
        return "ferramentas: pick, place, brush, road, patrol, paint, fence, invade";
    }
    if (verb == "choose") {  // a piece, or @Building (spaces as _)
        for (const std::string& g : edits.groups())
            if (edits.set_text(edits.pieces_of(g)) == what) return use_tool(Tool::pick), choose_set(edits.pieces_of(g)), "escolhido: " + g;
        if (what == "*") return choose_all(), "escolhidas: " + std::to_string(chosen.size()) + " pecas";
        if (!edits.find(what)) return "choose <peca>, @Predio ou * (tudo)";
        return use_tool(Tool::pick), choose(what, true), "escolhida: " + what;
    }
    if (verb == "contours") return contours = !contours, contours ? "curvas de nivel ligadas" : "curvas de nivel desligadas";
    if (verb == "frame") return frame_selected = true, "camera na escolha (como F)";
    if (verb == "settle") return pretend_settle = true, "assenta a escolha (como B)";
    if (verb == "hand") return use_tool(Tool::place), place_archetype = what, "na mao: " + what;
    if (verb == "panel") {
        bool* const which = what == "objects" ? &open.objects : what == "tuning" ? &open.tuning : what == "time" ? &open.time
                            : what == "models" ? &open.models : what == "help" ? &open.help : what == "steps" ? &open.steps : what == "notes" ? &open.notes : what == "ideas" ? &open.ideas : what == "versions" ? &open.versions : nullptr;
        if (!which) return "paineis: objects, tuning, time, models, help, steps, notes, ideas, versions";
        *which = !*which;
        return what + (*which ? ": aberto" : ": fechado");
    }
    if (verb == "word") {  // the box that changes a text of the panels
        std::string rest;
        std::getline(in, rest);
        return words::ask(what + rest), "caixa do texto: " + what + rest;
    }
    if (verb != "point") return "";
    if (what == "off") return pretend = false, "mouse de verdade";
    std::string click;
    std::istringstream number(what);
    if (!(number >> pretend_at[0]) || !(in >> pretend_at[1])) return "point <x> <y> [click|ctrl] (0 a 1) ou point off";
    pretend = true, in >> click, pretend_ctrl = click == "ctrl", pretend_click = pretend_ctrl || click == "click", pretend_bring = click == "bring";
    return "mouse em " + what;
}

Controls Editor::pretended(const Controls& real, int width, int height) {
    Controls c = real;
    c.settle = c.settle || pretend_settle, pretend_settle = false;
    if (!pretend) return c;
    c.mouse_x = pretend_at[0] * float(width), c.mouse_y = pretend_at[1] * float(height), c.mouse_away = false;
    c.mouse_left = c.mouse_left_down = pretend_click, c.ctrl = pretend_ctrl, c.bring = pretend_bring;
    pretend_click = pretend_ctrl = pretend_bring = false;
    return c;
}
