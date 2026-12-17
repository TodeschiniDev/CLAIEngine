// Propriedades of a building (or of several pieces), and the menu of the map's saved versions.
#include "editor_icons.h"
#include <algorithm>
#include "editor_ui.h"
#include "imgui.h"
#include "editor_ui_words.h"
#include "versions.h"

namespace {

std::string word(std::string group) {  // as a command takes it
    std::replace(group.begin(), group.end(), ' ', '_');
    return "@" + group;
}

// cables{}: the building's power (Energia: Gerador / sem energia); a source: who its network feeds.
void power_row(Editor& e, const std::string& building, const std::string& who, std::vector<std::string>& commands) {
    const CableRule& rule = e.edits.cable_rule();
    auto list = [](const std::vector<std::string>& v) {
        std::string t;
        for (const std::string& g : v) t += (t.empty() ? "" : ", ") + g;
        return t;
    };
    if (e.edits.source(building)) {
        std::vector<std::string> fed;
        for (const std::string& g : e.edits.network(building))
            if (!e.edits.source(g)) fed.push_back(g);
        ImGui::TextWrapped("%s para: %s", rule.label.c_str(), fed.empty() ? "nenhum prédio" : list(fed).c_str());
        if (ui::button("Ligar os sem " + rule.label + " ao mais perto")) commands.push_back("cable_all");
        ui::tip("Cada prédio sem " + rule.label + " ganha um fio em postes até a rede mais perto (torres não: bateria própria). Ctrl+Z desfaz.");
        return;
    }
    const std::vector<std::string> from = e.edits.powered_by(building);
    ImGui::TextWrapped("%s: %s", rule.label.c_str(), from.empty() ? (e.edits.alone(building) ? "própria" : "sem energia (apagado)") : ("rede de " + list(from)).c_str());
    ImGui::SetNextItemWidth(160 * ImGui::GetStyle().FontScaleMain);
    if (ImGui::BeginCombo("##energia", "Ligar à rede de...")) {
        for (const std::string& s : e.edits.sources())
            if (ImGui::Selectable(s.c_str())) commands.push_back("cable " + who + " " + word(s));
        ImGui::EndCombo();
    }
    ui::tip("Um fio em postes do ponto de conexão do prédio até o poste mais perto da rede desse gerador.");
    if (const Fence* cable = e.edits.cable_of(building)) {
        ImGui::SameLine();
        if (ui::button("Postes")) e.use_tool(Editor::Tool::fence), e.fence = cable->name, e.fence_point = -1, e.fence_gap = -1;
        ui::tip("Abre a ferramenta Muros com o fio que chega aqui: arraste um poste; escolha um poste e clique no chão para puxar outro fio dali.");
        ImGui::SameLine();
        if (ui::button("Tirar fios")) commands.push_back("cable " + who + " -");
        ui::tip("Tira os fios que terminam neste prédio. Ctrl+Z desfaz.");
    }
}

}  // namespace

void building_panel(Editor& e, const World& w, std::vector<std::string>& commands) {
    const std::string who = e.edits.set_text(e.chosen), building = who[0] == '@' ? e.edits.find(e.selected)->group : "";
    ImGui::TextDisabled("%zu peças", e.chosen.size());
    if (icon_button(ICON_SEARCH, "Ir até lá (F)")) e.frame_selected = true;
    ImGui::SameLine();
    if (icon_button(ICON_COPY, "Duplicar ao lado (Ctrl+D)")) commands.push_back(e.copy_beside(w));
    ImGui::SameLine();
    if (w.terrain.enabled) {
        if (icon_button(ICON_FLATTEN, "Aplainar o chão embaixo, na altura do piso")) commands.push_back("level_set " + who);
        ImGui::SameLine();
    }
    static std::string asked, ready;  // looked up once for each building chosen
    if (asked != building) asked = building, ready = e.edits.ready_made(building);
    if (!building.empty()) {
        if (!ready.empty()) {
            if (icon_button(ICON_RELOAD, "Atualizar o prédio: troca pela versão mais nova dele, no mesmo lugar e direção.\n"
                                         "O que você mudou nele à mão se perde; a pintura fica nas peças que não mudaram. Ctrl+Z desfaz."))
                commands.push_back("renew " + who);
            ImGui::SameLine();
        }
        if (icon_button(ICON_UNLINK, "Desfazer o prédio: as peças ficam no lugar, soltas")) commands.push_back("ungroup " + who);
        ImGui::SameLine();
    }
    if (icon_button(ICON_TRASH, "Apagar tudo (Delete)")) commands.push_back("delete_set " + who);
    ImGui::SameLine();
    help_mark("Arrastar leva tudo junto; M traz para onde o mouse aponta; e o anel ou Q / E gira. Os pontos de patrulha de dentro do prédio vão junto.\n"
              "Clique duplo numa peça: mexer só nela.");
    if (const auto levels = e.edits.levels_of(ready); !building.empty() && levels.size() > 1) {  // building{ of, level }
        ImGui::TextUnformatted("Nível");
        for (const auto& [n, level] : levels) {
            ImGui::SameLine();
            ImGui::BeginDisabled(level == ready);
            if (ui::button(std::to_string(n) + "##nivel")) commands.push_back("renew " + who + " " + level);
            ImGui::EndDisabled();
            if (level != ready) ui::tip("Trocar pelo nível " + std::to_string(n) + " (" + level + "), no mesmo lugar e direção. Ctrl+Z desfaz.");
        }
    }
    if (!building.empty() && !w.cables.to.empty()) power_row(e, building, who, commands);
    static char name[48] = "";
    static std::string of = "?";
    if (of != who) of = who, std::snprintf(name, sizeof name, "%s", building.c_str());
    ImGui::TextUnformatted(building.empty() ? "Juntar num prédio" : "Nome do prédio");
    ImGui::SetNextItemWidth(-FLT_MIN);
    const bool enter = ImGui::InputTextWithHint("##predio", "nome", name, sizeof name, ImGuiInputTextFlags_EnterReturnsTrue);
    if ((ImGui::Button(building.empty() ? "Juntar" : "Mudar o nome") || enter) && name[0] && building != name) commands.push_back("group " + who + " " + name);
}

void piece_of_building(Editor& e, const Placement& p, std::vector<std::string>& commands) {
    if (p.group.empty()) return;
    const std::string group = p.group, piece = p.name;
    if (icon_button(ICON_BUILDING, "Escolher o prédio inteiro")) e.choose_set(e.edits.pieces_of(group));
    ImGui::SameLine();
    if (icon_button(ICON_UNLINK "##tirar", "Tirar esta peça do prédio")) commands.push_back("ungroup " + piece);
    ImGui::SameLine();
    ImGui::TextUnformatted(group.c_str());
}

void versions_menu(const World& w, std::vector<std::string>& commands) {
    static char name[64] = "";
    static std::string sure;  // the version asked to go: one more click
    if (ImGui::IsWindowAppearing()) sure.clear();
    ui::separator("Salvar o mapa como está agora");
    ImGui::SetNextItemWidth(220 * ImGui::GetStyle().FontScaleMain);
    const bool enter = ImGui::InputTextWithHint("##versao", "nome da versão", name, sizeof name, ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    if ((ui::button("Salvar") || enter) && name[0]) commands.push_back(std::string("version_save ") + name), name[0] = 0;
    const std::vector<MapVersion> all = map_versions(w.map_folder);
    if (all.empty()) return;
    ui::separator("Versões salvas");
    for (const MapVersion& v : all) {
        ImGui::PushID(v.id.c_str());
        if (ui::button(ICON_AGAIN " Voltar")) commands.push_back("version_load " + v.id), ImGui::CloseCurrentPopup();
        ui::tip("O mapa fica como era nessa versão.\nO de agora é guardado antes, e Ctrl+Z também desfaz.");
        ImGui::SameLine();
        if (sure == v.id) {
            if (ui::button("Apagar mesmo")) commands.push_back("version_delete " + v.id), sure.clear();
        } else if (icon_button(ICON_TRASH, "Apagar esta versão")) {
            sure = v.id;
        }
        ImGui::SameLine();
        ImGui::Text("%s", v.name.c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("%s", v.when.c_str());
        ImGui::PopID();
    }
}
