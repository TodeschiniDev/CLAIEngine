#include "editor_ui.h"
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

void place_panel(Editor& e, const World& w, std::vector<std::string>& commands) {
    static char filter[64] = "";
    ImGui::Text("Colocar: %s", e.place_archetype.c_str());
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
    if (ImGui::BeginListBox("##pecas", {-1, 180})) {
        for (const std::string& name : e.catalog) {
            const std::string low = lower(name);
            if (!std::all_of(words.begin(), words.end(), [&](const std::string& word) { return low.find(word) != std::string::npos; }))
                continue;
            if (ImGui::Selectable(name.c_str(), name == e.place_archetype)) e.place_archetype = name;
        }
        ImGui::EndListBox();
    }
    (void)w;
    ImGui::Checkbox("Clique no chao coloca", &e.click_places);
    ImGui::Checkbox("Grade (G)", &e.grid);
    if (e.grid) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(60);
        ImGui::DragFloat("m", &e.grid_step, 0.05f, 0.25f, 8, "%.2f");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(60);
        ImGui::DragFloat("andar", &e.floor_step, 0.05f, 0.5f, 10, "%.2f");
    }
    ImGui::BeginDisabled(!e.center_hit || e.place_archetype.empty());
    if (ImGui::Button("Colocar no centro da tela")) commands.push_back(e.place_command(e.center[0], e.center[1], e.center[2]));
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

void terrain_panel(Editor& e) {
    static const char* const NAMES[] = {"Desligado", "Levantar", "Abaixar", "Suavizar", "Aplainar"};
    for (int i = 0; i < 5; i++) {
        if (i) ImGui::SameLine();
        if (ImGui::RadioButton(NAMES[i], e.brush == i)) e.brush = Editor::Brush(i), e.road_tool = e.road_tool && i == 0;
    }
    ImGui::SliderFloat("raio (m)", &e.brush_radius, 1, 30, "%.1f");
    ImGui::SliderFloat("forca", &e.brush_strength, 0.1f, 5, "%.1f");
    ImGui::TextWrapped("Com um pincel escolhido, o botao esquerdo esculpe (cada pincelada desfaz de uma vez). "
                        "Aplainar: deixa na altura onde a pincelada comecou. Salvo em game/terrain/.");
}

void road_panel(Editor& e, std::vector<std::string>& commands) {
    if (ImGui::Checkbox("Desenhar estradas", &e.road_tool) && e.road_tool) e.brush = Editor::none;
    static const char* const KINDS[] = {"street", "highway", "dirt"}, *const NAMES[] = {"Rua", "Rodovia", "Terra"};
    static const float WIDTHS[] = {8, 10, 5};
    for (int i = 0; i < 3; i++) {
        if (i) ImGui::SameLine();
        if (ImGui::RadioButton(NAMES[i], e.road_kind == KINDS[i])) e.road_kind = KINDS[i], e.road_width = WIDTHS[i];
    }
    ImGui::SliderFloat("largura (m)", &e.road_width, 3, 20, "%.1f");
    if (const Road* r = e.edits.road(e.road)) {
        ImGui::Text("%s: %zu pontos, ponto escolhido %d", r->name.c_str(), r->points.size(), e.road_point + 1);
        char b[64];
        std::snprintf(b, sizeof b, " %.2f", e.road_width);
        if (ImGui::Button("Aplicar tipo e largura")) commands.push_back("road_set " + r->name + " " + e.road_kind + b);
        ImGui::SameLine();
        if (ImGui::Button("Curva automatica no ponto") && e.road_point >= 0)
            commands.push_back("road_handle " + r->name + " " + std::to_string(e.road_point) + " auto");
        if (ImGui::Button("Nova estrada (proximo clique)")) e.road.clear(), e.road_point = -1;
        ImGui::SameLine();
        if (ImGui::Button("Apagar estrada")) commands.push_back("road_delete " + r->name);
    }
    ImGui::TextWrapped("Clique no chao: poe um ponto no fim da estrada escolhida (ou comeca uma). Arrastar um ponto o move; "
                       "arrastar as pontas brancas muda a curva. Delete tira o ponto escolhido. Salvo em game/roads/.");
}

}  // namespace

void editor_ui(Editor& e, World& w, std::vector<std::string>& commands) {
    ImGui::SetNextWindowPos({10, 10}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({380, 0}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Editor (Tab sai)");
    ImGui::TextWrapped("Botao direito + mouse: mira. W: vai para onde mira (S volta, A/D lados). Espaco / Shift: sobe / desce. Roda: aproxima. Clique: escolhe. "
                       "Arrastar: move. Q/E: gira. Ctrl+Z / Ctrl+Y: desfaz / refaz.");
    ImGui::BeginDisabled(!e.edits.can_undo());
    if (ImGui::Button("Desfazer")) commands.push_back("undo");
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!e.edits.can_redo());
    if (ImGui::Button("Refazer")) commands.push_back("redo");
    ImGui::EndDisabled();
    if (!e.message.empty()) ImGui::TextWrapped("%s", e.message.c_str());
    if (ImGui::CollapsingHeader("Objeto escolhido", ImGuiTreeNodeFlags_DefaultOpen)) selected_panel(e, commands);
    if (ImGui::CollapsingHeader("Colocar", ImGuiTreeNodeFlags_DefaultOpen)) place_panel(e, w, commands);
    if (w.terrain.enabled && ImGui::CollapsingHeader("Terreno (pincel)")) terrain_panel(e);
    if (w.terrain.enabled && ImGui::CollapsingHeader("Estradas")) road_panel(e, commands);
    if (ImGui::CollapsingHeader("Arquetipos (so a aparencia, vale na hora)")) archetype_panel(w, commands);
    ImGui::TextDisabled("Tudo e salvo sozinho em game/placed.lua.");
    ImGui::End();
}
