// The panels of the brush and the road tools (shown in Propriedades while that tool is on),
// and the small pieces all panels use.
#include "editor_ui.h"
#include "editor_icons.h"
#include "road_roundabout.h"
#include "imgui.h"
#include "editor_ui_words.h"
#include <algorithm>
#include <string>

void next_if_fits(float width) {
    const float right = ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + width;
    if (right <= ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x) ImGui::SameLine();
}
float radio_width(const char* label) {
    return ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize(words::say(label).c_str(), nullptr, true).x;
}

std::string fit_label(const char* label) {
    const std::string text = words::label(label), shown = text.substr(0, text.find("##"));
    const float room = ImGui::GetContentRegionAvail().x, wide = ImGui::CalcTextSize(shown.c_str()).x;
    if (ImGui::CalcItemWidth() + ImGui::GetStyle().ItemInnerSpacing.x + wide <= room) return text;
    ImGui::TextWrapped("%s", shown.c_str());
    words::said(label);
    ImGui::SetNextItemWidth(-FLT_MIN);
    return "##" + text;
}

void note(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", words::say(text).c_str());
    words::said(text);
    ImGui::PopStyleColor();
}

bool icon_button(const char* icon, const char* tip, bool on, bool enabled) {
    ImGui::BeginDisabled(!enabled);
    if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{0.85f, 0.62f, 0.1f, 1});  // yellow = in use
    else ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{1, 1, 1, 0.07f});
    const bool pressed = ImGui::Button(icon);
    words::said(tip);
    ImGui::PopStyleColor();
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", words::say(tip).c_str());
    return pressed;
}

void help_mark(const char* text) {
    ImGui::PushID(text);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{0, 0, 0, 0});
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    if (ImGui::Button(ICON_HELP)) ImGui::OpenPopup("mais");
    ImGui::PopStyleColor(2);
    words::said(text);
    auto say = [&] {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 24);
        ImGui::TextUnformatted(words::say(text).c_str());
        ImGui::PopTextWrapPos();
    };
    if (ImGui::BeginPopup("mais")) say(), ImGui::EndPopup();
    else if (ImGui::BeginItemTooltip()) say(), ImGui::EndTooltip();
    ImGui::PopID();
}

namespace {

// Its name above, the slider as wide as the panel.
void slider(const char* name, float* v, float from, float to, const char* format) {
    ui::text(name);
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::SliderFloat((std::string("##") + name).c_str(), v, from, to, format);
}

}  // namespace

void terrain_panel(Editor& e) {
    static const char* const ICONS[] = {"", ICON_RAISE, ICON_LOWER, ICON_SMOOTH, ICON_FLATTEN, ICON_CLEAR, ICON_TREE};
    static const char* const NAMES[] = {"", "Levantar", "Abaixar", "Suavizar", "Aplainar: deixa na altura onde o clique começou",
                                        "Tirar árvores e pedras", "Trazer de volta as árvores e pedras tiradas"};
    for (int i = 1; i < 7; i++) {
        if (i > 1) ImGui::SameLine();
        if (icon_button(ICONS[i], NAMES[i], e.brush == i)) e.brush = Editor::Brush(i);
    }
    slider("Raio", &e.brush_radius, 1, 30, "%.1f m");
    if (e.brush < Editor::clear) slider("Força", &e.brush_strength, 0.1f, 5, "%.1f");
}

void road_panel(Editor& e, std::vector<std::string>& commands) {
    static const char* const KINDS[] = {"street", "highway", "dirt"}, *const NAMES[] = {"Rua", "Rodovia", "Terra"};
    static const float WIDTHS[] = {8, 10, 5};
    const Road* r = e.edits.road(e.road);  // the chosen one: these change it; none: they are the next road's
    if (r && !ImGui::IsAnyItemActive()) e.road_kind = r->kind, e.road_width = float(r->width);
    bool set = false;
    for (int i = 0; i < 3; i++) {
        if (i) next_if_fits(radio_width(NAMES[i]));
        if (ui::radio(NAMES[i], e.road_kind == KINDS[i])) e.road_kind = KINDS[i], e.road_width = WIDTHS[i], set = true;
    }
    slider("Largura", &e.road_width, 3, 20, "%.1f m");
    set = set || ImGui::IsItemDeactivatedAfterEdit();
    if (r) {
        if (set) commands.push_back("road_set " + r->name + " " + e.road_kind + " " + std::to_string(e.road_width));
        static float walk = 0;  // the sidewalk on each side
        if (!ImGui::IsAnyItemActive()) walk = float(road_sidewalk(*r));
        slider("Calçada", &walk, 0, 2.5f, "%.1f m");
        if (ImGui::IsItemDeactivatedAfterEdit()) commands.push_back("road_sidewalk " + r->name + " " + std::to_string(walk));
        static float climb = 0, bank = 0;
        if (!ImGui::IsAnyItemActive()) climb = float(road_climb(*r)), bank = float(road_bank(*r));
        slider("Subida máxima", &climb, 2, 25, "%.0f%%");
        ui::tip("Quanto a estrada pode subir: 12% = 12 m de altura em 100 m.\nMais: acompanha o morro. Menos: corta ou aterra o morro.");
        if (ImGui::IsItemDeactivatedAfterEdit()) commands.push_back("road_climb " + r->name + " " + std::to_string(climb));
        slider("Barranco", &bank, 0.5f, 3, "%.1f m por metro de altura");
        ui::tip("Largura do barranco ao lado da estrada.\nMenos: mexe pouco no morro, corte íngreme. Mais: encosta suave.");
        if (ImGui::IsItemDeactivatedAfterEdit()) commands.push_back("road_bank " + r->name + " " + std::to_string(bank));
        double cx, cz;
        if (const double now = roundabout_radius(*r, cx, cz); now > 0) {  // the chosen road is a roundabout's ring
            static float radius = 0;
            if (!ImGui::IsAnyItemActive()) radius = float(now);
            slider("Raio desta rotatória", &radius, 6, 50, "%.1f m");
            if (ImGui::IsItemDeactivatedAfterEdit()) commands.push_back("road_ring " + r->name + " " + std::to_string(radius));
        }
        if (icon_button(ICON_CURVE, "Suavizar a curva no ponto escolhido", false, e.road_point >= 0))
            commands.push_back("road_handle " + r->name + " " + std::to_string(e.road_point) + " auto");
        ImGui::SameLine();
        if (icon_button(r->closed ? ICON_UNLINK : ICON_LINK, r->closed ? "Separar o fim do começo" : "Fechar o circuito: liga o fim ao começo"))
            commands.push_back("road_close " + r->name + (r->closed ? " off" : " on"));
        ImGui::SameLine();
        if (icon_button(ICON_PLUS, "Nova estrada (Esc): o próximo clique começa outra")) e.road.clear(), e.road_point = -1;
        ImGui::SameLine();
        if (icon_button(ICON_TRASH, "Apagar a estrada (Shift+Delete)")) commands.push_back("road_delete " + r->name);
    }
    if (!ui::header("Rotatória")) return;
    static const char* const SIZES[] = {"Pequena", "Média", "Grande"};
    static const float RADII[] = {12, 16, 22};
    for (int i = 0; i < 3; i++) {
        if (i) next_if_fits(radio_width(SIZES[i]));
        if (ui::radio(SIZES[i], e.roundabout_radius == RADII[i])) e.roundabout_radius = RADII[i];
    }
    slider("Raio", &e.roundabout_radius, 6, 50, "%.1f m");
    if (icon_button(ICON_RING, "Criar: clique aqui e depois num cruzamento (Esc cancela)", e.roundabout)) e.roundabout = !e.roundabout;
    if (e.roundabout) ImGui::SameLine(), ui::text("Clique num cruzamento");
}

void paint_panel(Editor& e) {
    static const char* const MODES[] = {"Lado da parede", "Só este bloco", "Interior inteiro"};
    for (int i = 0; i < 3; i++)
        if (ui::radio(MODES[i], e.paint_mode == i)) e.paint_mode = i;
    static const float COLORS[][3] = {{0.93f, 0.92f, 0.88f}, {0.85f, 0.78f, 0.62f}, {0.80f, 0.62f, 0.42f}, {0.72f, 0.30f, 0.24f}, {0.88f, 0.66f, 0.20f}, {0.45f, 0.60f, 0.42f},
                                      {0.36f, 0.58f, 0.60f}, {0.35f, 0.47f, 0.66f}, {0.55f, 0.45f, 0.62f}, {0.62f, 0.63f, 0.64f}, {0.36f, 0.37f, 0.39f}, {0.16f, 0.17f, 0.18f}};
    const float size = ImGui::GetFrameHeight() * 1.2f;
    for (int i = 0; i < 12; i++) {
        if (i) next_if_fits(size);
        ImGui::PushID(i);
        if (ImGui::ColorButton("cor", {COLORS[i][0], COLORS[i][1], COLORS[i][2], 1}, ImGuiColorEditFlags_NoTooltip, {size, size}))
            std::copy(COLORS[i], COLORS[i] + 3, e.paint_color), e.paint_remove = false;
        ImGui::PopID();
    }
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::ColorEdit3("##outra", e.paint_color, ImGuiColorEditFlags_DisplayHex)) e.paint_remove = false;
    if (icon_button(ICON_ERASER, "Borracha: tira a tinta", e.paint_remove)) e.paint_remove = !e.paint_remove;
}

void fence_panel(Editor& e, std::vector<std::string>& commands) {
    static const char* const KINDS[] = {"wall", "wood", "wire", "cable"}, *const NAMES[] = {"Muro", "Cerca de madeira", "Cerca de arame", "Cabo de energia"};
    const CableRule& rule = e.edits.cable_rule();
    const float HEIGHTS[] = {2.85f, 1.2f, 2.0f, float(rule.height)};
    const int kinds = rule.to.empty() ? 3 : 4;  // cables{} of the level: power lines too
    const char* source = rule.to.empty() ? "gerador" : rule.to[0].c_str();
    const Fence* f = e.edits.fence(e.fence);  // the chosen one: these change it; none: they are the next one's
    if (f && f->kind == "cable") {  // a power line: its network
        std::vector<std::string> on, gives;
        const auto nets = e.edits.power_nets();
        if (const int k = nets.line[size_t(std::find_if(e.edits.fences().begin(), e.edits.fences().end(), [&](const Fence& o) { return &o == f; }) - e.edits.fences().begin())]; k >= 0)
            for (const std::string& g : nets.nets[size_t(k)]) (e.edits.source(g) ? gives : on).push_back(g);
        auto list = [](const std::vector<std::string>& v) {
            std::string t;
            for (const std::string& g : v) t += (t.empty() ? "" : ", ") + g;
            return t;
        };
        if (gives.empty()) ImGui::TextWrapped("Rede sem %s: não dá energia.%s", source, on.empty() ? "" : (" Prédios nela: " + list(on) + ".").c_str());
        else ImGui::TextWrapped("Rede de %s. Energia para: %s.", list(gives).c_str(), on.empty() ? "nenhum prédio" : list(on).c_str());
        ImGui::TextDisabled("Um poste a até 3 m de um dos pontos de conexão de um prédio o liga (só um por prédio). Escolha um poste e clique no chão: o fio sai dali. "
                            "Arraste um poste; clique embaixo do fio põe outro; clique direito tira. Esc: outro.");
        return;
    }
    if (f && !ImGui::IsAnyItemActive()) e.fence_look = f->kind, e.fence_height = float(f->height);
    bool set = false;
    for (int i = 0; i < kinds; i++)
        if (ui::radio(NAMES[i], e.fence_look == KINDS[i])) {
            e.fence_look = KINDS[i], e.fence_height = HEIGHTS[i], set = true;
            if (i == 3) e.fence.clear(), e.fence_point = -1, f = nullptr, set = false;  // a wall does not become a cable: the next click starts one
        }
    if (e.fence_look == "cable") {
        ImGui::TextWrapped("O fio começa no gerador ou num poste da rede dele: clique nele e depois ponto por ponto, cada um é um poste. Um poste a até 3 m de um dos pontos amarelos de um prédio o liga (só um por prédio). X vermelho: ali não pode (estrada ou calçada a menos de 1,5 m, outro lado de um prédio já ligado, longe da rede).");
        return;
    }
    slider("Altura", &e.fence_height, 0.5f, 6, "%.2f m");
    set = set || ImGui::IsItemDeactivatedAfterEdit();
    if (f && set) commands.push_back("fence_set " + f->name + " " + e.fence_look + " " + std::to_string(e.fence_height));
    const bool gap = f && e.fence_gap >= 0 && e.fence_gap < int(f->gaps.size());
    if (gap && !ImGui::IsAnyItemActive()) e.gate_width = float(f->gaps[size_t(e.fence_gap)].width), e.gate_leaf = f->gaps[size_t(e.fence_gap)].gate;
    slider("Largura do vão", &e.gate_width, 1, 16, "%.1f m");
    ui::tip("Vãos encostados (menos de 1 m de muro entre eles) viram um só, com um portão só");
    if (gap && ImGui::IsItemDeactivatedAfterEdit()) commands.push_back("fence_gate_width " + f->name + " " + std::to_string(e.fence_gap) + " " + std::to_string(e.gate_width));
    if (ui::checkbox("Portão que abre", &e.gate_leaf) && gap)
        commands.push_back("fence_gate_leaf " + f->name + " " + std::to_string(e.fence_gap) + (e.gate_leaf ? " on" : " off"));
    ui::tip("Abre pelo botão da guarita mais perto (Peças, grupo Prédios)");
    if (icon_button(ICON_GATE, "Abrir um vão para o portão: clique aqui e depois nos muros (Esc ou aqui de novo termina)", e.fence_gate)) e.fence_gate = !e.fence_gate;
    if (f) {
        ImGui::SameLine();
        if (icon_button(f->closed ? ICON_UNLINK : ICON_LINK, f->closed ? "Separar o fim do começo" : "Fechar a volta: liga o fim ao começo", false, f->points.size() > 2))
            commands.push_back("fence_close " + f->name + (f->closed ? " off" : " on"));
        ImGui::SameLine();
        if (icon_button(ICON_PLUS, "Novo muro (Esc): o próximo clique começa outro")) e.fence.clear(), e.fence_point = -1;
        ImGui::SameLine();
        if (icon_button(ICON_TRASH, "Apagar o muro (Shift+Delete)")) commands.push_back("fence_delete " + f->name);
    }
    if (e.fence_gate) ui::text("Clique nos muros (Esc termina)");
}

void patrol_panel(Editor& e, std::vector<std::string>& commands) {
    const Patrol* p = e.edits.patrol(e.patrol);
    if (!p) return note("Clique no chão: ali nasce um soldado.");
    ImGui::Text("Ponto %d de %zu", e.patrol_point + 1, p->points.size());
    if (e.patrol_point >= 0 && e.patrol_point < int(p->points.size())) {
        static float wait = 0;  // seconds standing at the chosen point, looking around
        if (!ImGui::IsAnyItemActive()) wait = float(p->points[size_t(e.patrol_point)].wait);
        slider("Espera neste ponto", &wait, 0, 30, "%.0f s");
        if (ImGui::IsItemDeactivatedAfterEdit())
            commands.push_back("patrol_wait " + p->name + " " + std::to_string(e.patrol_point) + " " + std::to_string(wait));
    }
    if (icon_button(ICON_PLUS, "Nova patrulha (Esc): o próximo clique cria outro soldado")) e.patrol.clear(), e.patrol_point = -1;
    ImGui::SameLine();
    if (icon_button(ICON_TRASH, "Apagar a patrulha e o soldado (Shift+Delete)")) commands.push_back("patrol_delete " + p->name);
}

void invade_panel(Editor& e) {
    if (!e.edits.has_base()) {
        ImGui::TextWrapped("%s", words::say("Este mapa não tem base guardada em arquivo.").c_str());
        return;
    }
    if (ui::radio("Entradas", !e.invade_border)) e.invade_border = false;
    next_if_fits(radio_width("Borda"));
    if (ui::radio("Borda", e.invade_border)) e.invade_border = true;
    const BaseLot& b = e.edits.base();
    ImGui::Text("%zu %s", b.entries.size(), words::say(b.entries.size() == 1 ? "entrada" : "entradas").c_str());
    if (b.border.size() >= 3) ImGui::Text("%s: %zu %s", words::say("Borda").c_str(), b.border.size(), words::say("pontos").c_str());
    else ImGui::TextWrapped("%s", words::say("Sem borda: vence quem pega o cartão e se afasta o bastante.").c_str());
}
