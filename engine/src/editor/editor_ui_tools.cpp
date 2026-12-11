// The panels of the brush and the road tools (shown in Propriedades while that tool is on).
#include "editor_ui.h"
#include "editor_icons.h"
#include "road_roundabout.h"
#include "imgui.h"
#include <cstdio>
#include <string>

void next_if_fits(float width) {
    const float right = ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + width;
    if (right <= ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x) ImGui::SameLine();
}
float button_width(const char* label) { return ImGui::CalcTextSize(label, nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2; }
float radio_width(const char* label) {
    return ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize(label, nullptr, true).x;
}

std::string fit_label(const char* label) {
    const std::string text = label, shown = text.substr(0, text.find("##"));
    const float room = ImGui::GetContentRegionAvail().x, wide = ImGui::CalcTextSize(shown.c_str()).x;
    if (ImGui::CalcItemWidth() + ImGui::GetStyle().ItemInnerSpacing.x + wide <= room) return text;
    ImGui::TextWrapped("%s", shown.c_str());
    ImGui::SetNextItemWidth(-FLT_MIN);
    return "##" + text;
}

void note(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", text);
    ImGui::PopStyleColor();
}

namespace {

// A button that goes next to the last item if it fits there (else below it).
bool button_next(const char* label) {
    next_if_fits(button_width(label));
    return ImGui::Button(label);
}

}  // namespace

void terrain_panel(Editor& e) {
    static const char* const NAMES[] = {"Desligado", "Levantar", "Abaixar", "Suavizar", "Aplainar"};
    for (int i = 1; i < 5; i++) {
        if (i > 1) next_if_fits(radio_width(NAMES[i]));
        if (ImGui::RadioButton(NAMES[i], e.brush == i)) e.brush = Editor::Brush(i);
    }
    ImGui::SliderFloat(fit_label("raio (m)").c_str(), &e.brush_radius, 1, 30, "%.1f");
    ImGui::SliderFloat(fit_label("força").c_str(), &e.brush_strength, 0.1f, 5, "%.1f");
    ImGui::TextWrapped("Com um pincel escolhido, o botão esquerdo esculpe (cada pincelada desfaz de uma vez). "
                        "Aplainar: deixa na altura onde a pincelada começou. Salvo em game/terrain/.");
}

void road_panel(Editor& e, std::vector<std::string>& commands) {
    ImGui::SeparatorText("Nova estrada");
    static const char* const KINDS[] = {"street", "highway", "dirt"}, *const NAMES[] = {"Rua", "Rodovia", "Terra"};
    static const float WIDTHS[] = {8, 10, 5};
    for (int i = 0; i < 3; i++) {
        if (i) next_if_fits(radio_width(NAMES[i]));
        if (ImGui::RadioButton(NAMES[i], e.road_kind == KINDS[i])) e.road_kind = KINDS[i], e.road_width = WIDTHS[i];
    }
    ImGui::SliderFloat(fit_label("largura (m)").c_str(), &e.road_width, 3, 20, "%.1f");
    if (const Road* r = e.edits.road(e.road)) {
        ImGui::SeparatorText("Estrada escolhida");
        ImGui::TextWrapped("%s: %zu pontos, ponto escolhido %d", r->name.c_str(), r->points.size(), e.road_point + 1);
        char b[64];
        std::snprintf(b, sizeof b, " %.2f", e.road_width);
        if (ImGui::Button("Aplicar tipo e largura")) commands.push_back("road_set " + r->name + " " + e.road_kind + b);
        if (button_next(ICON_CURVE " Curva automática no ponto") && e.road_point >= 0)
            commands.push_back("road_handle " + r->name + " " + std::to_string(e.road_point) + " auto");
        if (button_next(r->closed ? ICON_CURVE " Abrir estrada" : ICON_CURVE " Fechar estrada (fim no começo)"))
            commands.push_back("road_close " + r->name + (r->closed ? " off" : " on"));
        if (button_next(ICON_PLUS " Nenhuma: próximo clique começa outra (Esc)")) e.road.clear(), e.road_point = -1;
        if (button_next(ICON_TRASH " Apagar estrada (Shift+Delete)")) commands.push_back("road_delete " + r->name);
        static float walk = 0;  // the chosen road's sidewalk (each side)
        if (!ImGui::IsAnyItemActive()) walk = float(road_sidewalk(*r));
        ImGui::SliderFloat(fit_label("calçada (m)").c_str(), &walk, 0, 2.5f, "%.1f");
        if (ImGui::IsItemDeactivatedAfterEdit()) commands.push_back("road_sidewalk " + r->name + " " + std::to_string(walk));
        double cx, cz;
        if (const double now = roundabout_radius(*r, cx, cz); now > 0) {  // the chosen road is a balão's ring
            static float radius = 0;
            if (!ImGui::IsAnyItemActive()) radius = float(now);
            ImGui::SliderFloat(fit_label("raio deste balão (m)").c_str(), &radius, 6, 50, "%.1f");
            if (ImGui::IsItemDeactivatedAfterEdit()) commands.push_back("road_ring " + r->name + " " + std::to_string(radius));
        }
    }
    ImGui::SeparatorText("Balão");
    static const char* const SIZES[] = {"Pequeno", "Médio", "Grande"};
    static const float RADII[] = {12, 16, 22};
    for (int i = 0; i < 3; i++) {
        if (i) next_if_fits(radio_width(SIZES[i]));
        if (ImGui::RadioButton(SIZES[i], e.roundabout_radius == RADII[i])) e.roundabout_radius = RADII[i];
    }
    ImGui::SliderFloat(fit_label("raio (m)##balao").c_str(), &e.roundabout_radius, 6, 50, "%.1f");
    if (e.roundabout) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{0.85f, 0.62f, 0.1f, 1});
    const bool was = e.roundabout;
    if (button_next(e.roundabout ? ICON_PLUS " Clique num cruzamento (Esc cancela)" : ICON_PLUS " Pôr balão num cruzamento"))
        e.roundabout = !e.roundabout;
    if (was) ImGui::PopStyleColor();
    note("Cada estrada fica num arquivo em game/roads/. Clique direito num ponto: apaga; com Shift, apaga a estrada.");
}


void patrol_panel(Editor& e, std::vector<std::string>& commands) {
    const Patrol* p = e.edits.patrol(e.patrol);
    if (!p) {
        ImGui::TextWrapped("Clique no chão para começar uma patrulha: ali nasce um soldado.");
    } else {
        ImGui::SeparatorText("Patrulha escolhida");
        ImGui::TextWrapped("%s: %zu pontos, ponto escolhido %d", p->name.c_str(), p->points.size(), e.patrol_point + 1);
        if (e.patrol_point >= 0 && e.patrol_point < int(p->points.size())) {
            static float wait = 0;  // seconds standing at the chosen point, looking around
            if (!ImGui::IsAnyItemActive()) wait = float(p->points[size_t(e.patrol_point)].wait);
            ImGui::SliderFloat(fit_label("espera neste ponto (s)").c_str(), &wait, 0, 30, "%.0f");
            if (ImGui::IsItemDeactivatedAfterEdit())
                commands.push_back("patrol_wait " + p->name + " " + std::to_string(e.patrol_point) + " " + std::to_string(wait));
        }
        if (button_next(ICON_PLUS " Nenhuma: próximo clique começa outra (Esc)")) e.patrol.clear(), e.patrol_point = -1;
        if (button_next(ICON_TRASH " Apagar patrulha e soldado (Shift+Delete)")) commands.push_back("patrol_delete " + p->name);
    }
    note("Cada patrulha fica num arquivo em game/patrols/. O soldado anda em volta: do último ponto volta ao primeiro. "
         "Bolinha em cima dele: amarela desconfiado, vermelha alerta, laranja procurando.");
}
