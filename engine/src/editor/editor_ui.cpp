#include "editor_ui.h"
#include "editor_icons.h"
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
    ImGui::TextWrapped("%s (%s)", p->name.c_str(), p->archetype.c_str());
    ImGui::DragFloat3(fit_label("posição x y z").c_str(), v, 0.05f, 0, 0, "%.2f");
    if (ImGui::IsItemDeactivatedAfterEdit())
        commands.push_back("move " + p->name + " " + fixed(v[0]) + " " + fixed(v[1]) + " " + fixed(v[2]));
    ImGui::SliderFloat(fit_label("giro (graus)").c_str(), &v[3], -180, 180, "%.0f");
    if (ImGui::IsItemDeactivatedAfterEdit()) commands.push_back("turn " + p->name + " " + fixed(v[3]));
    ImGui::DragFloat3(fit_label("caixa (metades)").c_str(), &v[4], 0.02f, 0.05f, 100, "%.2f");
    if (ImGui::IsItemDeactivatedAfterEdit())
        commands.push_back("resize " + p->name + " " + fixed(v[4]) + " " + fixed(v[5]) + " " + fixed(v[6]));
    if (ImGui::Button(ICON_COPY " Duplicar")) commands.push_back("copy " + p->name);
    next_if_fits(button_width(ICON_TRASH " Apagar"));
    if (ImGui::Button(ICON_TRASH " Apagar")) commands.push_back("delete " + p->name);
    if (p->archetype.find('/') != std::string::npos && ImGui::Button(ICON_RELOAD " Refazer colisão"))  // kit pieces
        commands.push_back("recollide " + p->archetype);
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

enum class Tool { pick, place, brush, road, patrol };
const char* const TOOL_NAMES[] = {"Escolher", "Colocar", "Pincel", "Estrada", "Patrulha"};
const char* const TOOL_ICONS[] = {ICON_PICK, ICON_PLACE, ICON_BRUSH, ICON_ROAD, ICON_PATROL};
const char* const TOOL_TIPS[] = {
    "Clique numa peça: escolhe. Ctrl+clique num soldado ou no jogador: janela com o que ele faz agora e os números dele. Setas: movem (vermelha x, verde altura, azul z); anel: gira. Arrastar a peça: move no chão. Q/E: gira. PageUp/PageDown: andar. F: vai até ela. Ctrl+D: copia ao lado. Delete: apaga.",
    "Clique no chão: põe a peça escolhida em Peças. Clique numa peça: escolhe ela (como em Escolher).",
    "Segure o botão esquerdo no chão: pinta o terreno. Tipo, raio e força em Propriedades. Ctrl+Z desfaz a pincelada.",
    "Clique no chão: põe ponto no fim da estrada escolhida (no começo, se o primeiro ponto estiver escolhido; no meio, se clicar sobre ela). Esc: nenhuma escolhida, o clique começa outra. O ponto gruda em pontos, no meio de outra estrada e em ângulos de 15°; Alt: sem encaixe. Arrastar ponto: move. Bolinhas rosa: curva (a prévia azul mostra antes de soltar). Quase num ponto, o clique não faz nada. Delete ou clique direito: tira o ponto; Shift+Delete ou Shift+clique direito: apaga a estrada. Balão: no painel, escolha o tamanho e clique num cruzamento.",
    "Cada patrulha é um soldado: clique no chão começa uma (o soldado nasce no primeiro ponto, com círculo) e os próximos cliques põem pontos depois do escolhido. Ele anda em volta, do último ponto de volta ao primeiro. Arrastar ponto: move. Ctrl+clique num ponto: janela dele (espera). Clique direito ou Delete: tira o ponto; com Shift, a patrulha. Esc: nenhuma escolhida. Espera em cada ponto: no painel."};

Tool tool_of(const Editor& e) {
    return e.patrol_tool ? Tool::patrol : e.road_tool ? Tool::road : e.brush != Editor::none ? Tool::brush : e.click_places ? Tool::place : Tool::pick;
}

void set_tool(Editor& e, Tool t) {
    e.road_tool = t == Tool::road;
    e.patrol_tool = t == Tool::patrol;
    e.click_places = t == Tool::place;
    if (t != Tool::brush) e.brush = Editor::none;
    else if (e.brush == Editor::none) e.brush = Editor::raise;
}

void toolbar(Editor& e, const World& w, std::vector<std::string>& commands) {
    const int count = w.terrain.enabled ? 5 : 2;
    const Tool now = tool_of(e);
    for (int i = 0; i < count; i++) {  // keys 1..4 too
        if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey(ImGuiKey_1 + i), false)) set_tool(e, Tool(i));
        const bool on = now == Tool(i);
        const std::string label = std::string(TOOL_ICONS[i]) + " " + TOOL_NAMES[i];
        if (i) next_if_fits(button_width(label.c_str()));
        if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{0.85f, 0.62f, 0.1f, 1});  // yellow = the tool in use
        if (ImGui::Button(label.c_str())) set_tool(e, Tool(i));
        if (on) ImGui::PopStyleColor();
        ImGui::SetItemTooltip("Tecla %d. %s", i + 1, TOOL_TIPS[i]);
    }
    next_if_fits(button_width(ICON_UNDO) * 2 + 40);
    ImGui::BeginDisabled(!e.edits.can_undo());
    if (ImGui::Button(ICON_UNDO)) commands.push_back("undo");
    ImGui::SetItemTooltip("Desfazer (Ctrl+Z)");
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!e.edits.can_redo());
    if (ImGui::Button(ICON_REDO)) commands.push_back("redo");
    ImGui::SetItemTooltip("Refazer (Ctrl+Y)");
    ImGui::EndDisabled();
    next_if_fits(button_width(ICON_PLUS " Jogador aqui") + 30);
    const bool armed = e.player_pick;  // lit while waiting for the click on the ground
    if (armed) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
    if (ImGui::Button(ICON_PLUS " Jogador aqui"))
        e.player_pick = !armed, e.message = armed ? "" : "clique no chao onde o jogador deve ficar";
    if (armed) ImGui::PopStyleColor();
    ImGui::SetItemTooltip("Aperte e clique no chão: o jogador vai para lá. Fica guardado: R e abrir o jogo começam lá. Tab volta ao jogo.");
    if (e.player_moved) {
        next_if_fits(button_width("Início normal") + 30);
        if (ImGui::Button("Início normal")) commands.push_back("player_reset");
        ImGui::SetItemTooltip("Esquece o \"Jogador aqui\": R e abrir o jogo voltam a começar onde a fase manda.");
    }
    next_if_fits(radio_width(ICON_GRID " Grade"));
    ImGui::Checkbox(ICON_GRID " Grade", &e.grid);
    ImGui::SetItemTooltip("G liga/desliga. Peças e pontos caem na grade; giro de 90 graus.");
    if (e.grid) {
        next_if_fits(70 * ImGui::GetStyle().FontScaleMain);
        ImGui::SetNextItemWidth(70 * ImGui::GetStyle().FontScaleMain);
        ImGui::DragFloat("##passo", &e.grid_step, 0.05f, 0.25f, 8, "%.2f m");
        ImGui::SetItemTooltip("Tamanho da grade");
        next_if_fits(70 * ImGui::GetStyle().FontScaleMain);
        ImGui::SetNextItemWidth(70 * ImGui::GetStyle().FontScaleMain);
        ImGui::DragFloat("##andar", &e.floor_step, 0.05f, 0.5f, 10, "andar %.2f m");
        ImGui::SetItemTooltip("Altura de um andar (PageUp / PageDown)");
    }
}

void help(const Editor& e) {
    ImGui::TextColored({1, 0.78f, 0.15f, 1}, "%s %s:", TOOL_ICONS[int(tool_of(e))], TOOL_NAMES[int(tool_of(e))]);
    ImGui::SameLine();
    ImGui::TextWrapped("%s", TOOL_TIPS[int(tool_of(e))]);
    note("Câmera: botão direito + mouse olha; WASD anda; botão direito + Q/E desce/sobe; Shift rápido; roda aproxima.");
    if (!e.message.empty()) ImGui::TextWrapped("> %s", e.message.c_str());
}

}  // namespace

void editor_ui(Editor& e, World& w, Thumbnails& thumbs, std::vector<std::string>& commands) {
    static bool shown[PANEL_COUNT] = {true, true, true, true, true, true, true}, hidden = false;
    if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F1, false)) hidden = !hidden;
    if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F, false)) e.frame_selected = true;
    gizmo_draw(e, e.picture_width, e.picture_height);
    if (hidden) return;
    layout_frame(shown);
    if (shown[0] && ImGui::Begin(PANEL_NAMES[0], &shown[0])) toolbar(e, w, commands);
    if (shown[0]) ImGui::End();
    if (shown[1] && ImGui::Begin(PANEL_NAMES[1], &shown[1])) pieces_panel(e, thumbs, commands);
    if (shown[1]) ImGui::End();
    if (shown[2] && ImGui::Begin(PANEL_NAMES[2], &shown[2])) {
        const Tool t = tool_of(e);
        if (t == Tool::brush) terrain_panel(e);
        else if (t == Tool::road) road_panel(e, commands);
        else if (t == Tool::patrol) patrol_panel(e, commands);
        else selected_panel(e, commands);
    }
    if (shown[2]) ImGui::End();
    if (shown[3] && ImGui::Begin(PANEL_NAMES[3], &shown[3])) {
        note("Só a aparência; vale na hora.");
        archetype_panel(w, commands);
    }
    if (shown[3]) ImGui::End();
    if (shown[4] && ImGui::Begin(PANEL_NAMES[4], &shown[4])) help(e);
    if (shown[4]) ImGui::End();
    if (shown[5] && ImGui::Begin(PANEL_NAMES[5], &shown[5])) objects_panel(e, commands);
    if (shown[5]) ImGui::End();
    if (shown[6] && ImGui::Begin(PANEL_NAMES[6], &shown[6])) tuning_panel(e, w, commands);
    if (shown[6]) ImGui::End();
    inspect_window(e, w, commands);
}
