// The Objetos panel: everything placed with the editor (like Unity's Hierarchy). Click chooses it, double
// click (or F) takes the camera there; right button: copy, delete. Also draws the gizmo's lines on top.
#include "editor_icons.h"
#include "editor_ui.h"
#include "imgui.h"
#include <algorithm>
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
    ImGui::InputTextWithHint("##busca_obj", ICON_SEARCH " buscar (nome ou peça)", filter, sizeof filter);
    const std::string want = lower(filter);
    const std::vector<Placement>& all = e.edits.placed();
    ImGui::TextDisabled("%zu objetos", all.size());
    if (!ImGui::BeginChild("##objetos")) {
        ImGui::EndChild();
        return;
    }
    for (const Placement& p : all) {
        std::string piece = p.archetype.substr(p.archetype.find('/') == std::string::npos ? 0 : p.archetype.find('/') + 1);
        if (piece.rfind("SM_", 0) == 0) piece = piece.substr(3);
        if (!want.empty() && lower(p.name + " " + p.archetype).find(want) == std::string::npos) continue;
        const std::string label = piece + "##" + p.name;
        const bool chosen = p.name == e.selected;
        if (ImGui::Selectable(label.c_str(), chosen, ImGuiSelectableFlags_AllowDoubleClick)) {
            e.selected = p.name;
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) e.frame_selected = true;
        }
        if (chosen && ImGui::IsWindowAppearing()) ImGui::SetScrollHereY();
        ImGui::SetItemTooltip("%s (%s)\nx %.2f  y %.2f  z %.2f  giro %.0f°", p.name.c_str(), p.archetype.c_str(), p.x, p.y, p.z, p.yaw);
        if (ImGui::BeginPopupContextItem()) {
            e.selected = p.name;
            if (ImGui::MenuItem(ICON_EYE " Ir até ele", "F")) e.frame_selected = true;
            if (ImGui::MenuItem(ICON_COPY " Duplicar", "Ctrl+D")) commands.push_back("copy " + p.name);
            if (ImGui::MenuItem(ICON_TRASH " Apagar", "Delete")) commands.push_back("delete " + p.name);
            ImGui::EndPopup();
        }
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
