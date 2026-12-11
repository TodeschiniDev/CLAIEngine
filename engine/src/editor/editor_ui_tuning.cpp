// The Ajustes do jogo panel: the numbers the game declared with tunable{}, by group, as sliders. Each change
// goes out as "tune NAME value" (valid at once, saved in game/tuning.lua).
#include "editor_icons.h"
#include "editor_ui.h"
#include "imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace {

// The poses playing now (objects' value "pose"): their numbers are the ones shown (tunable pose=).
std::vector<std::string> poses_now(const World& w) {
    std::vector<std::string> out;
    for (const Object& o : w.state.objects)
        if (auto v = o.values.find("pose"); v != o.values.end() && v->second.text && !v->second.str.empty()) out.push_back(v->second.str);
    return out;
}

// The sliders of the tunables of one behavior ("" = all), by group. Each change: "tune NAME value".
// A pose's numbers only in a frame of that pose shown by the time bar ('poses'), never mixed with the rest.
void sliders(const World& w, const std::string& behavior, std::vector<std::string>& commands,
             const std::vector<std::string>* poses = nullptr) {
    std::string group;
    for (const Tunable& t : w.tunables) {
        if (!behavior.empty() && t.behavior != behavior) continue;
        const bool in_pose = poses && std::find(poses->begin(), poses->end(), t.pose) != poses->end();
        if (poses ? !in_pose : !t.pose.empty()) continue;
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

}  // namespace

// Back in time: the last seconds played, frame by frame, and the same moves again with the numbers changed.
static void time_bar(const Editor::TimeBar& t, std::vector<std::string>& commands) {
    ImGui::SeparatorText("Voltar no tempo");
    if (t.last <= t.first) return note("Jogue um pouco (Tab): os últimos 5 segundos ficam guardados aqui.");
    int frame = int(t.now - t.first);
    const int frames = int(t.last - t.first);
    ImGui::SetNextItemWidth(-90 * ImGui::GetStyle().FontScaleMain);
    if (ImGui::SliderInt("##time", &frame, 0, frames, "quadro %d")) commands.push_back("rewind " + std::to_string(t.first + frame));
    ImGui::SetItemTooltip("Arraste para ver os últimos segundos, quadro a quadro (60 por segundo).");
    ImGui::SameLine();
    if (ImGui::ArrowButton("##back", ImGuiDir_Left)) commands.push_back("rewind " + std::to_string(t.now > t.first ? t.now - 1 : t.first));
    ImGui::SameLine();
    if (ImGui::ArrowButton("##ahead", ImGuiDir_Right)) commands.push_back("rewind " + std::to_string(std::min(t.last, t.now + 1)));
    note((std::to_string(float(t.last - t.now) / 60).substr(0, 4) + " s antes do fim").c_str());
    if (ImGui::Button(t.watching ? "Parar o lance" : "Ver o lance")) commands.push_back("watch");
    ImGui::SetItemTooltip("Repete a animação deste quadro sem parar. Mude os números abaixo enquanto ela roda:\n"
                          "o lance é refeito na hora com eles.");
    ImGui::SameLine();
    bool slow = t.slow;
    if (ImGui::Checkbox("Câmera lenta", &slow)) commands.push_back("watch_slow");
    if (ImGui::Button("Refazer daqui")) commands.push_back("redo");
    ImGui::SetItemTooltip("Joga de novo deste quadro até o fim, com os mesmos comandos e os números de agora.\n"
                          "Mude um número abaixo e refaça para comparar.");
}

void tuning_panel(const Editor& e, const World& w, std::vector<std::string>& commands) {
    time_bar(e.time, commands);
    if (!w.test_switches.empty()) {  // the game's test tools (test_switch{}): a box each, its key in the hint
        ImGui::SeparatorText("Testes");
        for (const TestSwitch& t : w.test_switches) {
            bool on = switch_is_on(w, t.name);
            const std::string label = t.text + (t.key.empty() ? "" : " (" + t.key + ")") + "##" + t.name;
            if (ImGui::Checkbox(label.c_str(), &on)) commands.push_back("switch " + t.name);
        }
    }
    if (w.tunables.empty()) {
        note("Este jogo não tem ajustes (tunable{} no jogo).");
        return;
    }
    note("Vale na hora, jogando (Tab). Fica em game/tuning.lua; o botão " ICON_UNDO " volta ao número do jogo. "
         "Atalho: Ctrl+clique num soldado ou no jogador mostra só os números dele (e o que está fazendo).");
    if (ImGui::Button("Tudo como o jogo")) commands.push_back("tune_reset_all");
    ImGui::SetItemTooltip("Volta todos os números ao que o jogo traz.");
    const bool any_pose = std::any_of(w.tunables.begin(), w.tunables.end(), [](const Tunable& t) { return !t.pose.empty(); });
    if (any_pose) {  // the animation of the frame shown, alone at the top: no changing another one by mistake
        const std::vector<std::string> poses = e.time.back ? poses_now(w) : std::vector<std::string>{};
        const bool here = std::any_of(w.tunables.begin(), w.tunables.end(), [&](const Tunable& t) {
            return !t.pose.empty() && std::find(poses.begin(), poses.end(), t.pose) != poses.end(); });
        ImGui::SeparatorText("Animação deste quadro");
        if (here) sliders(w, "", commands, &poses);
        else note("Os números de uma animação aparecem aqui com a barra acima parada num quadro dela.");
        ImGui::SeparatorText("Resto do jogo");
    }
    sliders(w, "", commands);
}

void inspect_window(Editor& e, const World& w, std::vector<std::string>& commands) {
    const Object* o = nullptr;
    for (const Object& k : w.state.objects)
        if (!e.inspected.empty() && k.name == e.inspected) o = &k;
    if (!o) return e.inspected.clear();
    bool open = true;
    const bool point = e.inspected_point >= 0;
    const std::string title = (o->behavior == "player" ? std::string("Jogador") : o->name) + (point ? ": patrulha" : "") +
                              "###inspect_" + o->name + (point ? "_point" : "");
    // Next to the mouse, always inside the game's window (never a window of its own outside it).
    const ImGuiViewport* view = ImGui::GetMainViewport();
    const float width = 360 * ImGui::GetStyle().FontScaleMain, tall = view->WorkSize.y * (point ? 0.2f : 0.6f);
    const float x = std::clamp(ImGui::GetMousePos().x + 24, view->WorkPos.x, view->WorkPos.x + view->WorkSize.x - width);
    const float y = std::clamp(ImGui::GetMousePos().y - 40, view->WorkPos.y, view->WorkPos.y + view->WorkSize.y - tall);
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Appearing);
    ImGui::SetNextWindowSize(ImVec2(width, tall), ImGuiCond_Appearing);
    if (ImGui::Begin(title.c_str(), &open, ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse)) {
        const Patrol* route = e.edits.patrol(o->name);
        if (route && e.inspected_point >= 0 && e.inspected_point < int(route->points.size())) {  // a point: the route only
            ImGui::SeparatorText(("Ponto " + std::to_string(e.inspected_point + 1) + " de " + std::to_string(route->points.size())).c_str());
            static float wait = 0;  // seconds standing at the point, looking around
            if (!ImGui::IsAnyItemActive()) wait = float(route->points[size_t(e.inspected_point)].wait);
            ImGui::SliderFloat(fit_label("espera neste ponto (s)").c_str(), &wait, 0, 30, "%.0f");
            if (ImGui::IsItemDeactivatedAfterEdit())
                commands.push_back("patrol_wait " + route->name + " " + std::to_string(e.inspected_point) + " " + std::to_string(wait));
            note("O soldado para aqui olhando em volta. Ctrl+clique no soldado: os números dele.");
        } else {
            auto status = o->values.find("status");  // what it is doing now (the game writes it; paused in the editor)
            if (status != o->values.end() && status->second.text) {
                ImGui::SeparatorText("Agora");
                ImGui::TextWrapped("%s", status->second.str.c_str());
            }
            bool any = false;
            for (const Tunable& t : w.tunables) any = any || t.behavior == o->behavior;
            if (any) {
                note(o->behavior == "player" ? "Números do jogador." : "Vale para todos os soldados (os mesmos do painel Ajustes do jogo).");
                sliders(w, o->behavior, commands);
            } else {
                note("Nada a ajustar neste personagem (tunable{} com behavior no jogo).");
            }
        }
    }
    ImGui::End();
    if (!open) e.inspected.clear(), e.inspected_point = -1;
}
