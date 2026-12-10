// The panels of the brush and the road tools (shown in Propriedades while that tool is on).
#include "editor_ui.h"
#include "editor_icons.h"
#include "imgui.h"
#include <cstdio>

void terrain_panel(Editor& e) {
    static const char* const NAMES[] = {"Desligado", "Levantar", "Abaixar", "Suavizar", "Aplainar"};
    for (int i = 1; i < 5; i++) {
        if (i > 1) ImGui::SameLine();
        if (ImGui::RadioButton(NAMES[i], e.brush == i)) e.brush = Editor::Brush(i);
    }
    ImGui::SliderFloat("raio (m)", &e.brush_radius, 1, 30, "%.1f");
    ImGui::SliderFloat("força", &e.brush_strength, 0.1f, 5, "%.1f");
    ImGui::TextWrapped("Com um pincel escolhido, o botão esquerdo esculpe (cada pincelada desfaz de uma vez). "
                        "Aplainar: deixa na altura onde a pincelada começou. Salvo em game/terrain/.");
}

void road_panel(Editor& e, std::vector<std::string>& commands) {
    ImGui::SeparatorText("Nova estrada");
    static const char* const KINDS[] = {"street", "highway", "dirt"}, *const NAMES[] = {"Rua", "Rodovia", "Terra"};
    static const float WIDTHS[] = {8, 10, 5};
    for (int i = 0; i < 3; i++) {
        if (i) ImGui::SameLine();
        if (ImGui::RadioButton(NAMES[i], e.road_kind == KINDS[i])) e.road_kind = KINDS[i], e.road_width = WIDTHS[i];
    }
    ImGui::SliderFloat("largura (m)", &e.road_width, 3, 20, "%.1f");
    if (const Road* r = e.edits.road(e.road)) {
        ImGui::SeparatorText("Estrada escolhida");
        ImGui::Text("%s: %zu pontos, ponto escolhido %d", r->name.c_str(), r->points.size(), e.road_point + 1);
        char b[64];
        std::snprintf(b, sizeof b, " %.2f", e.road_width);
        if (ImGui::Button("Aplicar tipo e largura")) commands.push_back("road_set " + r->name + " " + e.road_kind + b);
        ImGui::SameLine();
        if (ImGui::Button(ICON_CURVE " Curva automática no ponto") && e.road_point >= 0)
            commands.push_back("road_handle " + r->name + " " + std::to_string(e.road_point) + " auto");
        if (r->closed ? ImGui::Button(ICON_CURVE " Abrir estrada") : ImGui::Button(ICON_CURVE " Fechar estrada (fim no começo)"))
            commands.push_back("road_close " + r->name + (r->closed ? " off" : " on"));
        if (ImGui::Button(ICON_PLUS " Nenhuma: próximo clique começa outra (Esc)")) e.road.clear(), e.road_point = -1;
        ImGui::SameLine();
        if (ImGui::Button(ICON_TRASH " Apagar estrada")) commands.push_back("road_delete " + r->name);
    }
    ImGui::TextDisabled("Cada estrada fica num arquivo em game/roads/.");
}

