#include "editor_ui.h"
#include "editor_ui_layout.h"
#include "imgui.h"
#include <algorithm>
#include <cctype>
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

void selected_panel(Editor& e, std::vector<std::string>& commands) {
    const Placement* p = e.edits.find(e.selected);
    if (!p) {
        ImGui::TextWrapped("Clique num objeto colocado pelo editor para escolher.");
        return;
    }
    if (object_draft.key != p->name || !ImGui::IsAnyItemActive())
        object_draft = {p->name, {float(p->x), float(p->y), float(p->z), float(p->yaw), float(p->box[0]),
                                  float(p->box[1]), float(p->box[2])}};
    float* v = object_draft.v;
    ImGui::Text("%s (%s)", p->name.c_str(), p->archetype.c_str());
    ImGui::DragFloat3("posicao x y z", v, 0.05f, 0, 0, "%.2f");
    if (ImGui::IsItemDeactivatedAfterEdit())
        commands.push_back("move " + p->name + " " + fixed(v[0]) + " " + fixed(v[1]) + " " + fixed(v[2]));
    ImGui::SliderFloat("giro (graus)", &v[3], -180, 180, "%.0f");
    if (ImGui::IsItemDeactivatedAfterEdit()) commands.push_back("turn " + p->name + " " + fixed(v[3]));
    ImGui::DragFloat3("caixa (metades)", &v[4], 0.02f, 0.05f, 100, "%.2f");
    if (ImGui::IsItemDeactivatedAfterEdit())
        commands.push_back("resize " + p->name + " " + fixed(v[4]) + " " + fixed(v[5]) + " " + fixed(v[6]));
    if (ImGui::Button("Duplicar (Ctrl+D)")) commands.push_back("copy " + p->name);
    ImGui::SameLine();
    if (ImGui::Button("Apagar (Delete)")) commands.push_back("delete " + p->name);
    if (p->archetype.find('/') != std::string::npos && ImGui::Button("Refazer colisao"))  // kit pieces
        commands.push_back("recollide " + p->archetype);
}

void place_panel(Editor& e, std::vector<std::string>& commands) {
    static char filter[64] = "";
    ImGui::InputTextWithHint("##busca", "buscar (ex.: wall door)", filter, sizeof filter);
    // Every word typed must be in the name (any case).
    auto lower = [](std::string s) {
        for (char& c : s) c = char(std::tolower((unsigned char)c));
        return s;
    };
    std::vector<std::string> words;
    for (std::string f = lower(filter), word; const char c : f + " ")
        if (c == ' ') {
            if (!word.empty()) words.push_back(word);
            word.clear();
        } else {
            word += c;
        }
    if (ImGui::BeginListBox("##pecas", {-1, -ImGui::GetFrameHeightWithSpacing()})) {
        for (const std::string& name : e.catalog) {
            const std::string low = lower(name);
            if (!std::all_of(words.begin(), words.end(), [&](const std::string& word) { return low.find(word) != std::string::npos; }))
                continue;
            if (ImGui::Selectable(name.c_str(), name == e.place_archetype)) e.place_archetype = name;
        }
        ImGui::EndListBox();
    }
    ImGui::BeginDisabled(!e.center_hit || e.place_archetype.empty());
    if (ImGui::Button("Colocar no centro da tela", {-1, 0})) commands.push_back(e.place_command(e.center[0], e.center[1], e.center[2]));
    ImGui::EndDisabled();
}

// Archetype numbers (only the picture): seen while dragging, one command when the mouse lets go.
void archetype_panel(World& w, std::vector<std::string>& commands) {
    for (auto& [name, a] : w.archetypes) {
        if (!ImGui::TreeNode(name.c_str())) continue;
        for (const AdjustableField& f : adjustable_fields()) {
            if (f.name[0] == 'h' && a.hold.visual.empty()) continue;  // hold.* only with something held
            const std::string key = name + " " + f.name;
            std::vector<double> now = archetype_numbers(a, f.name);
            float v[3];
            const bool mine = archetype_draft.key == key;
            for (int i = 0; i < f.count; i++) v[i] = mine ? archetype_draft.v[i] : float(now[size_t(i)]);
            const float speed = std::string(f.name).find("turn") != std::string::npos ? 0.5f : 0.005f;
            ImGui::PushID(key.c_str());
            const bool changed = ImGui::DragScalarN(f.name, ImGuiDataType_Float, v, f.count, speed, nullptr, nullptr, "%.3f");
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

enum class Tool { pick, place, brush, road };
const char* const TOOL_NAMES[] = {"Escolher", "Colocar", "Pincel", "Estrada"};
const char* const TOOL_TIPS[] = {
    "Clique numa peca: escolhe. Arrastar: move. Q/E: gira. PageUp/PageDown: sobe/desce um andar. Ctrl+D: copia ao lado. Delete: apaga.",
    "Clique no chao: poe a peca escolhida em Pecas. Clique numa peca: escolhe ela (como em Escolher).",
    "Segure o botao esquerdo no chao: pinta o terreno. Tipo, raio e forca em Propriedades. Ctrl+Z desfaz a pincelada.",
    "Clique no chao: poe ponto no fim da estrada escolhida (ou comeca uma). Arrastar ponto: move. Pontas brancas: curva. Delete: tira o ponto."};

Tool tool_of(const Editor& e) {
    return e.road_tool ? Tool::road : e.brush != Editor::none ? Tool::brush : e.click_places ? Tool::place : Tool::pick;
}

void set_tool(Editor& e, Tool t) {
    e.road_tool = t == Tool::road;
    e.click_places = t == Tool::place;
    if (t != Tool::brush) e.brush = Editor::none;
    else if (e.brush == Editor::none) e.brush = Editor::raise;
}

void toolbar(Editor& e, const World& w, std::vector<std::string>& commands) {
    const int count = w.terrain.enabled ? 4 : 2;
    const Tool now = tool_of(e);
    for (int i = 0; i < count; i++) {  // keys 1..4 too
        if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey(ImGuiKey_1 + i), false)) set_tool(e, Tool(i));
        if (i) ImGui::SameLine();
        const bool on = now == Tool(i);
        if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{0.85f, 0.62f, 0.1f, 1});  // yellow = the tool in use
        const std::string label = std::to_string(i + 1) + " " + TOOL_NAMES[i];
        if (ImGui::Button(label.c_str())) set_tool(e, Tool(i));
        if (on) ImGui::PopStyleColor();
        ImGui::SetItemTooltip("%s", TOOL_TIPS[i]);
    }
    ImGui::SameLine(0, 30);
    ImGui::BeginDisabled(!e.edits.can_undo());
    if (ImGui::Button("< Desfazer")) commands.push_back("undo");
    ImGui::SetItemTooltip("Ctrl+Z");
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!e.edits.can_redo());
    if (ImGui::Button("Refazer >")) commands.push_back("redo");
    ImGui::SetItemTooltip("Ctrl+Y");
    ImGui::EndDisabled();
    ImGui::SameLine(0, 30);
    ImGui::Checkbox("Grade", &e.grid);
    ImGui::SetItemTooltip("G liga/desliga. Pecas e pontos caem na grade; giro de 90 graus.");
    if (e.grid) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(70 * ImGui::GetStyle().FontScaleMain);
        ImGui::DragFloat("##passo", &e.grid_step, 0.05f, 0.25f, 8, "%.2f m");
        ImGui::SetItemTooltip("Tamanho da grade");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(70 * ImGui::GetStyle().FontScaleMain);
        ImGui::DragFloat("##andar", &e.floor_step, 0.05f, 0.5f, 10, "andar %.2f m");
        ImGui::SetItemTooltip("Altura de um andar (PageUp / PageDown)");
    }
}

void help(const Editor& e) {
    ImGui::TextColored({1, 0.78f, 0.15f, 1}, "%s:", TOOL_NAMES[int(tool_of(e))]);
    ImGui::SameLine();
    ImGui::TextWrapped("%s", TOOL_TIPS[int(tool_of(e))]);
    ImGui::TextDisabled("Camera: botao direito + mouse olha; WASD anda; botao direito + Q/E desce/sobe; Shift rapido; roda aproxima.");
    if (!e.message.empty()) ImGui::TextWrapped("> %s", e.message.c_str());
}

}  // namespace

void editor_ui(Editor& e, World& w, std::vector<std::string>& commands) {
    static bool shown[PANEL_COUNT] = {true, true, true, true, true}, hidden = false;
    if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F1, false)) hidden = !hidden;
    if (hidden) return;
    layout_frame(shown);
    if (shown[0] && ImGui::Begin(PANEL_NAMES[0], &shown[0])) toolbar(e, w, commands);
    if (shown[0]) ImGui::End();
    if (shown[1] && ImGui::Begin(PANEL_NAMES[1], &shown[1])) place_panel(e, commands);
    if (shown[1]) ImGui::End();
    if (shown[2] && ImGui::Begin(PANEL_NAMES[2], &shown[2])) {
        const Tool t = tool_of(e);
        if (t == Tool::brush) terrain_panel(e);
        else if (t == Tool::road) road_panel(e, commands);
        else selected_panel(e, commands);
    }
    if (shown[2]) ImGui::End();
    if (shown[3] && ImGui::Begin(PANEL_NAMES[3], &shown[3])) {
        ImGui::TextDisabled("So a aparencia; vale na hora.");
        archetype_panel(w, commands);
    }
    if (shown[3]) ImGui::End();
    if (shown[4] && ImGui::Begin(PANEL_NAMES[4], &shown[4])) help(e);
    if (shown[4]) ImGui::End();
}
