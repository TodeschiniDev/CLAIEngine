// The Objetos panel: everything placed with the editor (like Unity's Hierarchy). Click chooses it, double
// click (or F) takes the camera there; right button: copy, delete. Also draws the gizmo's lines on top.
#include "editor_icons.h"
#include "editor_ui.h"
#include "imgui.h"
#include <algorithm>
#include <map>
#include <cctype>

namespace {

std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower((unsigned char)c));
    return s;
}

}  // namespace

void objects_panel(Editor& e, std::vector<std::string>& commands) {
    static char filter[64] = "";
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##busca_obj", ICON_SEARCH " buscar", filter, sizeof filter);
    const std::string want = lower(filter);
    if (const int n = e.edits.tradable(); n > 0) {
        if (ImGui::Button(("Trocar " + std::to_string(n) + " blocos por modelos").c_str(), {-1, 0})) commands.push_back("trade_blocks");
        ImGui::SetItemTooltip("Os blocos que já têm modelo (pinheiros, montes de minério). Ctrl+Z desfaz.");
    }
    const std::vector<Placement>& all = e.edits.placed();
    if (!ImGui::BeginChild("##objetos")) {
        ImGui::EndChild();
        return;
    }
    auto row = [&](const Placement& p, const std::string& label) {
        const bool chosen = p.name == e.selected;
        if (ImGui::Selectable((label + "##" + p.name).c_str(), chosen, ImGuiSelectableFlags_AllowDoubleClick)) {
            e.use_tool(Tool::pick), e.choose(p.name, true), e.open.objects = true;  // the list stays, the tool changes
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) e.frame_selected = true;
        }
        ImGui::SetItemTooltip("x %.2f  y %.2f  z %.2f  rotação %.0f°\nClique duplo: ir até ela", p.x, p.y, p.z, p.yaw);
        if (ImGui::BeginPopupContextItem()) {
            e.choose(p.name, true);
            if (ImGui::MenuItem(ICON_EYE " Ir até ela", "F")) e.frame_selected = true;
            if (ImGui::MenuItem(ICON_COPY " Duplicar", "Ctrl+D")) commands.push_back("copy " + p.name);
            if (ImGui::MenuItem(ICON_TRASH " Apagar", "Delete")) commands.push_back("delete " + p.name);
            ImGui::EndPopup();
        }
    };
    const std::string whole = e.chosen_building();
    auto building = [&](const std::string& g) {
        const std::vector<std::string> them = e.edits.pieces_of(g);
        const bool is = whole == g;
        if (ImGui::Selectable((std::string(ICON_BUILDING " ") + g + "##predio").c_str(), is, ImGuiSelectableFlags_AllowDoubleClick)) {
            e.use_tool(Tool::pick), e.choose_set(them), e.open.objects = true;
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) e.frame_selected = true;
        }
        ImGui::SetItemTooltip("%zu peças. Clique duplo: ir até lá", them.size());
    };
    std::map<std::string, std::vector<std::string>> buildings;  // first; copies ("Torre", "Torre 2") together
    for (const std::string& g : e.edits.groups())
        if (want.empty() || lower(g).find(want) != std::string::npos) buildings[g.substr(0, g.find_last_not_of("0123456789 ") + 1)].push_back(g);
    for (const auto& [stem, them] : buildings) {
        if (them.size() < 3) {
            for (const std::string& g : them) building(g);
        } else if (ImGui::TreeNodeEx(("##" + stem).c_str(), ImGuiTreeNodeFlags_SpanAvailWidth, ICON_BUILDING " %s (%zu)", stem.c_str(), them.size())) {
            for (const std::string& g : them) building(g);
            ImGui::TreePop();
        }
    }
    std::map<std::string, std::vector<const Placement*>> kinds;  // equal pieces together, closed
    for (const Placement& p : all)
        if (want.empty() || lower(p.name + " " + p.archetype + " " + piece_name(p.archetype)).find(want) != std::string::npos)
            kinds[piece_name(p.archetype)].push_back(&p);
    for (const auto& [piece, them] : kinds) {
        if (them.size() == 1) {
            ImGui::Indent(ImGui::GetTreeNodeToLabelSpacing());
            row(*them[0], piece);
            ImGui::Unindent(ImGui::GetTreeNodeToLabelSpacing());
            continue;
        }
        const bool inside = std::any_of(them.begin(), them.end(), [&](const Placement* p) { return p->name == e.selected; });
        const ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth | (inside ? ImGuiTreeNodeFlags_Selected : 0);
        if (!ImGui::TreeNodeEx(piece.c_str(), flags, "%s (%zu)", piece.c_str(), them.size())) continue;
        for (size_t i = 0; i < them.size(); i++) row(*them[i], piece + " " + std::to_string(i + 1));
        ImGui::TreePop();
    }
    ImGui::EndChild();
}

void gizmo_draw(const Editor& e, int width, int height) {
    if ((e.gizmo_lines.empty() && e.gizmo_labels.empty()) || width <= 0 || height <= 0) return;
    ImGuiViewport* main = ImGui::GetMainViewport();
    const float sx = main->Size.x / float(width), sy = main->Size.y / float(height);
    ImDrawList* list = ImGui::GetBackgroundDrawList(main);  // over the game, under the panels
    for (const Editor::Line& l : e.gizmo_lines)
        list->AddLine({main->Pos.x + l.x0 * sx, main->Pos.y + l.y0 * sy}, {main->Pos.x + l.x1 * sx, main->Pos.y + l.y1 * sy}, l.color, l.thick);
    for (const Editor::Label& t : e.gizmo_labels) {  // on a dark box, so it reads on any ground
        const ImVec2 at{main->Pos.x + t.x * sx, main->Pos.y + t.y * sy}, size = ImGui::CalcTextSize(t.text.c_str());
        list->AddRectFilled({at.x - 4, at.y - 2}, {at.x + size.x + 4, at.y + size.y + 2}, IM_COL32(15, 15, 15, 200), 4);
        list->AddText(at, IM_COL32(255, 255, 255, 255), t.text.c_str());
    }
}
