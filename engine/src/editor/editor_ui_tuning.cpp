// The Ajustes do jogo panel: the numbers the game declared with tunable{}, by group, as sliders. Each change
// goes out as "tune NAME value" (valid at once, saved in game/tuning.lua).
#include "editor_icons.h"
#include "editor_ui.h"
#include "imgui.h"
#include <cmath>
#include <cstdio>
#include <string>

void tuning_panel(const World& w, std::vector<std::string>& commands) {
    if (w.tunables.empty()) {
        note("Este jogo não tem ajustes (tunable{} no jogo).");
        return;
    }
    note("Vale na hora, jogando (Tab). Fica em game/tuning.lua; o botão " ICON_UNDO " volta ao número do jogo.");
    if (ImGui::Button("Tudo como o jogo")) commands.push_back("tune_reset_all");
    ImGui::SetItemTooltip("Volta todos os números ao que o jogo traz.");
    std::string group;
    for (const Tunable& t : w.tunables) {
        if (t.group != group) ImGui::SeparatorText((group = t.group).c_str());
        auto it = w.tuning.find(t.name);
        float v = it == w.tuning.end() || it->second.text ? float(t.value) : float(it->second.number);
        ImGui::PushID(t.name.c_str());
        const bool changed = std::fabs(v - float(t.value)) > 1e-6f;
        const char* format = t.max - t.min <= 2 ? "%.2f" : t.max - t.min <= 20 ? "%.1f" : "%.0f";
        ImGui::BeginDisabled(!changed);
        if (ImGui::SmallButton(ICON_UNDO)) commands.push_back("tune_reset " + t.name);
        ImGui::EndDisabled();
        ImGui::SetItemTooltip("Volta a %g (o número do jogo)", t.value);
        ImGui::SameLine();
        if (changed) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4{1, 0.78f, 0.15f, 1});  // yellow = yours
        if (ImGui::SliderFloat(fit_label((t.text + "##v").c_str()).c_str(), &v, float(t.min), float(t.max), format)) {
            char b[64];
            std::snprintf(b, sizeof b, " %.4g", double(v));
            commands.push_back("tune " + t.name + b);
        }
        if (changed) ImGui::PopStyleColor();
        ImGui::SetItemTooltip("%s (%s). Jogo: %g. Ctrl+clique: digitar o número.", t.text.c_str(), t.name.c_str(), t.value);
        ImGui::PopID();
    }
}
