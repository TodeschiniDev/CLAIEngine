// The numbers of the chosen piece (Propriedades) and of the models (Modelos: only the picture).
#include "editor_icons.h"
#include "editor_ui.h"
#include "imgui.h"
#include <algorithm>
#include <cstdio>

namespace {

std::string fixed(double v) {
    char b[24];
    std::snprintf(b, sizeof b, "%.3f", v);
    return b;
}

// Numbers being dragged in the panel (sent as one command when the mouse lets go, so undo takes one step).
struct Draft {
    std::string key;  // what they belong to ("placed_3" or "hero hold.offset")
    float v[7] = {0, 0, 0, 0, 0, 0, 0};
};
Draft object_draft, archetype_draft;

}  // namespace

void selected_panel(Editor& e, const World& w, std::vector<std::string>& commands) {
    const Placement* p = e.edits.find(e.selected);
    if (!p) return;
    if (object_draft.key != p->name || !ImGui::IsAnyItemActive())
        object_draft = {p->name, {float(p->x), float(p->y), float(p->z), float(p->yaw), float(p->box[0]) * 2,
                                  float(p->box[1]) * 2, float(p->box[2]) * 2}};
    float* v = object_draft.v;
    const bool kit = p->archetype.find('/') != std::string::npos;
    if (icon_button(ICON_SEARCH, "Ir até ela (F)")) e.frame_selected = true;
    ImGui::SameLine();
    if (icon_button(ICON_COPY, "Duplicar ao lado (Ctrl+D)")) commands.push_back("copy " + p->name);
    ImGui::SameLine();
    if (w.terrain.enabled) {
        if (icon_button(ICON_FLATTEN, "Aplainar o chão embaixo, na altura do pé dela")) commands.push_back("level_set " + p->name);
        ImGui::SameLine();
    }
    if (kit) {
        if (icon_button(ICON_RELOAD, "Refazer a forma de colisão (linhas verdes) a partir do modelo")) commands.push_back("recollide " + p->archetype);
        ImGui::SameLine();
    }
    if (icon_button(ICON_TRASH, "Apagar (Delete)")) commands.push_back("delete " + p->name);
    ImGui::SameLine();
    help_mark("Na cena: as setas movem (vermelha x, verde altura, azul z), o anel gira e arrastar a peça leva ela pelo chão ou para cima de outra.");
    piece_of_building(e, *p, commands);
    ImGui::TextUnformatted("Posição x, y, z (m)");
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::DragFloat3("##posicao", v, 0.05f, 0, 0, "%.2f");
    if (ImGui::IsItemDeactivatedAfterEdit())
        commands.push_back("move " + p->name + " " + fixed(v[0]) + " " + fixed(v[1]) + " " + fixed(v[2]));
    ImGui::TextUnformatted("Rotação");
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::SliderFloat("##rotacao", &v[3], -180, 180, "%.0f°");
    if (ImGui::IsItemDeactivatedAfterEdit()) commands.push_back("turn " + p->name + " " + fixed(v[3]));
    if (kit) return;  // collides by its own shape
    ImGui::TextUnformatted("Tamanho da colisão x, y, z (m)");
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::DragFloat3("##caixa", &v[4], 0.02f, 0.1f, 200, "%.2f");
    if (ImGui::IsItemDeactivatedAfterEdit())
        commands.push_back("resize " + p->name + " " + fixed(v[4] / 2) + " " + fixed(v[5] / 2) + " " + fixed(v[6] / 2));
}

// Archetype numbers (only the picture): seen while dragging, one command when the mouse lets go.
void models_panel(World& w, std::vector<std::string>& commands) {
    ImGui::TextDisabled("Só a aparência");
    ImGui::SameLine();
    help_mark("Tamanho, velocidade das animações e como o item fica na mão. Não muda a física nem as regras.");
    for (auto& [name, a] : w.archetypes) {
        if (name.find('/') != std::string::npos || !ImGui::TreeNode(name.c_str())) continue;  // kit pieces: too many, nothing to adjust
        for (const AdjustableField& f : adjustable_fields()) {
            if (f.name[0] == 'h' && a.hold.visual.empty()) continue;  // hold.* only with something held
            const std::string key = name + " " + f.name;
            std::vector<double> now = archetype_numbers(a, f.name);
            float v[3];
            const bool mine = archetype_draft.key == key;
            for (int i = 0; i < f.count; i++) v[i] = mine ? archetype_draft.v[i] : float(now[size_t(i)]);
            const float speed = std::string(f.name).find("turn") != std::string::npos ? 0.5f : 0.005f;
            ImGui::PushID(key.c_str());
            const bool changed = ImGui::DragScalarN(fit_label(f.name).c_str(), ImGuiDataType_Float, v, f.count, speed, nullptr, nullptr, "%.3f");
            if (changed) {  // see it now (the command, with undo, goes when the mouse lets go)
                archetype_draft.key = key;
                std::copy(v, v + f.count, archetype_draft.v);
                adjust_archetype(a, f.name, std::vector<double>(v, v + f.count));
            }
            if (ImGui::IsItemDeactivatedAfterEdit()) {
                std::string c = "adjust " + key;
                for (int i = 0; i < f.count; i++) c += " " + fixed(v[i]);
                commands.push_back(c);
                archetype_draft.key.clear();
            }
            ImGui::PopID();
        }
        ImGui::TreePop();
    }
}
