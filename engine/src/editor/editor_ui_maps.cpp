// The menu "Mapas e bases" of the top bar: open another map of the game; the map's bases (base_slots.h): open one, a new one
// (empty lot), a copy, rename, delete (editor_bases.cpp runs them).
#include "base_slots.h"
#include "editor_icons.h"
#include "editor_ui.h"
#include "editor_ui_words.h"
#include "imgui.h"
#include <algorithm>
#include <filesystem>

void maps_menu(const Editor& e, const World& w, std::vector<std::string>& commands) {
    static char name[48] = "";
    static std::string sure;  // the base asked to go: one more click
    if (ImGui::IsWindowAppearing()) sure.clear(), name[0] = 0;
    ui::separator("Abrir mapa");
    std::vector<std::string> maps;
    std::error_code err;
    for (const auto& m : std::filesystem::directory_iterator(w.folder + "/maps", err))
        if (m.is_directory()) maps.push_back(m.path().filename().string());
    std::sort(maps.begin(), maps.end());
    const std::string open = std::filesystem::path(w.map_folder).filename().string();
    for (const std::string& m : maps) {
        ImGui::PushID(m.c_str());
        ImGui::BeginDisabled(m == open);
        if (ui::button(ICON_MAP " " + m)) commands.push_back("map_open " + m), ImGui::CloseCurrentPopup();
        ImGui::EndDisabled();
        if (m == open) ImGui::SameLine(), ImGui::TextDisabled("aberto");
        ImGui::PopID();
    }
    ui::separator("Bases deste mapa");
    if (!e.edits.base().on) return note("Este mapa não tem lote de base.");
    const std::string now = e.edits.base().name.empty() ? FIRST_BASE : e.edits.base().name;
    std::vector<std::string> all = base_names(w.map_folder);
    if (std::find(all.begin(), all.end(), now) == all.end()) all.push_back(now);
    for (const std::string& b : all) {
        ImGui::PushID(b.c_str());
        if (b == now) {
            ImGui::TextDisabled("em uso");
        } else {
            if (ui::button(ICON_AGAIN " Abrir")) commands.push_back("base_open " + b), ImGui::CloseCurrentPopup();
            ui::tip("O lote fica com esta base. A de agora já está salva, e Ctrl+Z também volta.");
            ImGui::SameLine();
            if (sure == b) {
                if (ui::button("Apagar mesmo")) commands.push_back("base_delete " + b), sure.clear();
            } else if (icon_button(ICON_TRASH, "Apagar esta base (fica guardada em bases/apagadas)")) {
                sure = b;
            }
        }
        ImGui::SameLine();
        ImGui::Text("%s", b.c_str());
        ImGui::PopID();
    }
    ImGui::SetNextItemWidth(220 * ImGui::GetStyle().FontScaleMain);
    ImGui::InputTextWithHint("##base", "nome (vazio: Base 2, 3...)", name, sizeof name);
    const std::string given = name[0] ? std::string(" ") + name : "";
    if (ui::button("Nova base")) commands.push_back("base_new" + given), name[0] = 0;
    ui::tip("Mesmo lote, entradas e borda, sem nada dentro. A de agora fica salva.");
    ImGui::SameLine();
    if (ui::button("Copiar esta")) commands.push_back("base_copy" + given), name[0] = 0;
    ui::tip("Uma cópia da base em uso, com o nome escrito; você continua na cópia.");
    ImGui::SameLine();
    ImGui::BeginDisabled(!name[0]);
    if (ui::button("Renomear esta")) commands.push_back("base_rename" + given), name[0] = 0;
    ImGui::EndDisabled();
}
