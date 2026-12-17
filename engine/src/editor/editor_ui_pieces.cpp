// The Pecas panel (Colocar tool): a click puts the piece in the hand, following the mouse.
// The panel: the archetypes that can be placed, as pictures (or a list), by group, with search.
#include "editor_icons.h"
#include "editor_ui.h"
#include "imgui.h"
#include "editor_ui_words.h"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <set>

namespace {

std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower((unsigned char)c));
    return s;
}

// Group of a piece: a kit piece "city/SM_Bld_Wall_01" is in "Bld"; the rest in "Outros".
std::string group_of(const std::string& name) {
    const size_t slash = name.find('/');
    if (slash == std::string::npos) return "Outros";
    if (name.rfind("building/", 0) == 0) return "Prédios";
    std::string rest = name.substr(slash + 1);
    if (rest.rfind("SM_", 0) == 0) rest = rest.substr(3);
    const size_t cut = rest.find('_');
    return cut == std::string::npos ? "Outros" : rest.substr(0, cut);
}

}  // namespace

std::string piece_name(const std::string& archetype) {
    std::string s = archetype.substr(archetype.find('/') == std::string::npos ? 0 : archetype.find('/') + 1);
    if (s.rfind("SM_", 0) == 0) s = s.substr(3);
    std::replace(s.begin(), s.end(), '_', ' ');
    return s;
}

namespace {

std::vector<std::string> recent;  // chosen lately, newest first

void choose(Editor& e, const std::string& name) {
    e.place_archetype = name, e.place_lift = 0, e.player_pick = false;
    recent.erase(std::remove(recent.begin(), recent.end(), name), recent.end());
    recent.insert(recent.begin(), name);
    if (recent.size() > 12) recent.pop_back();
}

void tile(Editor& e, Thumbnails& thumbs, const std::string& name, float side) {
    ImGui::PushID(name.c_str());
    ImGui::BeginGroup();
    const bool chosen = name == e.place_archetype;
    void* tex = thumbs.picture(name);
    bool clicked = tex ? ImGui::ImageButton("##p", ImTextureRef(ImTextureID(intptr_t(tex))), {side, side})
                       : ImGui::Button(ICON_PLACE, {side + 2 * ImGui::GetStyle().FramePadding.x, side + 2 * ImGui::GetStyle().FramePadding.y});
    if (chosen)  // yellow = chosen
        ImGui::GetWindowDrawList()->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), IM_COL32(255, 200, 40, 255), 3.0f, 0, 3.0f);
    if (ImGui::BeginItemTooltip()) {
        ImGui::TextUnformatted(piece_name(name).c_str());
        if (tex) ImGui::Image(ImTextureRef(ImTextureID(intptr_t(tex))), {256, 256});
        ImGui::EndTooltip();
    }
    std::string label = piece_name(name);  // without its group (the first word): the end is what tells them apart
    if (const size_t cut = label.find(' '); cut != std::string::npos && name.find('/') != std::string::npos) label = label.substr(cut + 1);
    const float width = ImGui::GetItemRectSize().x;
    while (label.size() > 1 && ImGui::CalcTextSize(label.c_str()).x > width) label.pop_back();
    ImGui::TextUnformatted(label.c_str());
    ImGui::EndGroup();
    if (clicked) choose(e, name);
    ImGui::PopID();
}

}  // namespace

void pieces_panel(Editor& e, Thumbnails& thumbs) {
    static char filter[64] = "";
    static std::string group = "Todas";
    static bool pictures = true;
    std::set<std::string> groups;
    for (const std::string& name : e.catalog) groups.insert(group_of(name));
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.45f);
    if (ImGui::BeginCombo("##grupo", group.c_str())) {
        for (const char* fixed : {"Todas", "Recentes"})
            if (ImGui::Selectable(fixed, group == fixed)) group = fixed;
        ImGui::Separator();
        for (const std::string& g : groups)
            if (ImGui::Selectable(g.c_str(), group == g)) group = g;
        ImGui::EndCombo();
    }
    ui::tip("Grupo");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-ImGui::GetFrameHeightWithSpacing());
    ImGui::InputTextWithHint("##busca", ICON_SEARCH " buscar", filter, sizeof filter);
    ImGui::SameLine();
    if (icon_button(pictures ? ICON_LIST : ICON_GALLERY, pictures ? "Ver em lista" : "Ver em fotos")) pictures = !pictures;
    std::vector<std::string> words;  // every word typed must be in the name (any case)
    for (std::string f = lower(filter), word; const char c : f + " ")
        if (c == ' ') {
            if (!word.empty()) words.push_back(word);
            word.clear();
        } else {
            word += c;
        }
    std::vector<std::string> shown;
    for (const std::string& name : group == "Recentes" ? recent : e.catalog) {
        const std::string low = lower(name);
        if ((group == "Todas" || group == "Recentes" || group_of(name) == group) &&
            std::all_of(words.begin(), words.end(), [&](const std::string& w) { return low.find(w) != std::string::npos; }))
            shown.push_back(name);
    }
    if (ImGui::BeginChild("##pecas", {-1, -1})) {
        const float room = ImGui::GetContentRegionAvail().x, around = 2 * ImGui::GetStyle().FramePadding.x + ImGui::GetStyle().ItemSpacing.x;
        const int columns = pictures ? std::max(1, int(room / (64 * ImGui::GetStyle().FontScaleMain + around))) : 1;
        const float side = std::floor(room / float(columns) - around);  // the pictures fill the width
        ImGuiListClipper rows;  // only the rows on screen (their pictures are the ones asked for)
        rows.Begin((int(shown.size()) + columns - 1) / columns);
        while (rows.Step())
            for (int r = rows.DisplayStart; r < rows.DisplayEnd; r++)
                for (int c = 0; c < columns && size_t(r * columns + c) < shown.size(); c++) {
                    const std::string& name = shown[size_t(r * columns + c)];
                    if (!pictures) {
                        if (ImGui::Selectable((piece_name(name) + "##" + name).c_str(), name == e.place_archetype)) choose(e, name);
                        continue;
                    }
                    if (c) ImGui::SameLine();
                    tile(e, thumbs, name, side);
                }
    }
    ImGui::EndChild();
}
