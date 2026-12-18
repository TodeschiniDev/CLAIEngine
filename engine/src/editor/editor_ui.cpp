#include "editor_ui.h"
#include "editor_ui_layout.h"
#include "imgui.h"
#include "editor_ui_words.h"

// Which panels are on screen follows what is being done: Pecas and Objetos with the Colocar tool; Propriedades
// with something to show (a chosen piece, or the tool's own settings); the others when their icon is on.
void editor_ui(Editor& e, World& w, Thumbnails& thumbs, std::vector<std::string>& commands) {
    static Editor::OpenPanels before;
    Editor::OpenPanels& open = e.open;
    static bool hidden = false;
    static Tool last = Tool::pick;
    if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F1, false)) hidden = !hidden;
    if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F, false)) e.frame_selected = true;
    gizmo_draw(e, e.picture_width, e.picture_height);
    message_now(e);
    if (hidden) return;
    words::refresh();
    top_bar(e, w, commands);
    layout_frame();
    if (e.contours && w.terrain.enabled) heights_legend();
    const Tool t = e.tool();
    const bool changed = t != last, placing = t == Tool::place;
    last = t;
    // A panel with its icon: comes to the front of its tabs when opened, its x turns the icon off.
    auto panel = [&](int which, bool& on, bool was, auto&& inside) {
        if (!on) return;
        if (!was) ImGui::SetNextWindowFocus();
        if (ui::begin(PANEL_NAMES[which] + 3, PANEL_NAMES[which], &on)) inside();
        ImGui::End();
    };
    if (placing) {
        if (ui::begin(PANEL_NAMES[0] + 3, PANEL_NAMES[0])) pieces_panel(e, thumbs);
        ImGui::End();
        if (ui::begin(PANEL_NAMES[1] + 3, PANEL_NAMES[1])) objects_panel(e, commands);
        ImGui::End();
        if (changed) ImGui::SetWindowFocus(PANEL_NAMES[0]);
    } else {
        panel(1, open.objects, before.objects, [&] { objects_panel(e, commands); });
    }
    const bool piece = !e.placing() && e.edits.find(e.selected);
    if (t == Tool::brush || t == Tool::road || t == Tool::patrol || t == Tool::paint || t == Tool::fence || t == Tool::invade || piece) {
        const std::string building = e.chosen_building();
        const std::string title = t == Tool::brush ? "Terreno" : t == Tool::road ? "Estrada" : t == Tool::patrol ? "Patrulha" : t == Tool::paint ? "Pintura" : t == Tool::fence ? "Muro" : t == Tool::invade ? "Invasão"
                                  : e.many() ? (building.empty() ? std::string("Várias peças") : building)
                                  : piece_name(e.edits.find(e.selected)->archetype);
        if (changed) ImGui::SetNextWindowFocus();
        if (ui::begin(title, PANEL_NAMES[2])) {
            if (t == Tool::brush) terrain_panel(e);
            else if (t == Tool::road) road_panel(e, commands);
            else if (t == Tool::patrol) patrol_panel(e, commands);
            else if (t == Tool::paint) paint_panel(e);
            else if (t == Tool::fence) fence_panel(e, commands);
            else if (t == Tool::invade) invade_panel(e);
            else if (e.many()) building_panel(e, w, commands);
            else selected_panel(e, w, commands);
        }
        ImGui::End();
    }
    panel(3, open.tuning, before.tuning, [&] { tuning_panel(e, w, commands); });
    panel(4, open.models, before.models, [&] { models_panel(w, commands); });
    panel(5, open.time, before.time, [&] { time_panel(e.time, commands); });
    panel(6, open.steps, before.steps, [&] { steps_panel(e.notebook, thumbs); });
    panel(7, open.notes, before.notes, [&] { notes_panel(e.notebook, thumbs); });
    panel(8, open.ideas, before.ideas, [&] { ideas_panel(e.notebook, thumbs); });
    help_window(e);
    inspect_window(e, w, commands);
    words::frame();
    before = open;
}
