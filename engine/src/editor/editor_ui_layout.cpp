#include "editor_ui_layout.h"
#include "imgui.h"
#include "editor_ui_words.h"
#include "imgui_internal.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

const char* const PANEL_NAMES[PANEL_COUNT] = {"###Peças", "###Objetos", "###Propriedades", "###Ajustes do jogo", "###Aparência dos modelos",
                                              "###Linha do tempo", "###Próximos passos", "###Anotações", "###Ideias"};

// Until v0.9.93 a panel was found by its title; now by what comes after ###, so the owner can change the title.
std::string panels_by_id(std::string ini) {
    for (const char* name : PANEL_NAMES) {
        const std::string old = "[Window][" + std::string(name + 3) + "]";
        for (size_t at = ini.find(old); at != std::string::npos; at = ini.find(old, at + 1)) ini.insert(at + 9, "###");
    }
    return ini;
}

namespace {

std::string pending;        // a layout to load before the next frame
bool make_default = false;  // put the default layout back in the next frame
float scale = 0, pending_scale = 0;

std::string layouts_folder() { return std::string(editor_settings_folder()) + "layouts/"; }

std::vector<std::string> saved_layouts() {
    std::vector<std::string> out;
    std::error_code e;
    for (const auto& f : std::filesystem::directory_iterator(layouts_folder(), e))
        if (f.path().extension() == ".ini") out.push_back(f.path().stem().string());
    std::sort(out.begin(), out.end());
    return out;
}

void set_scale(float s) {
    ImGuiStyle fresh;
    ImGui::StyleColorsDark(&fresh);
    fresh.FrameRounding = fresh.WindowRounding = fresh.TabRounding = 3;
    fresh.Colors[ImGuiCol_CheckMark] = fresh.Colors[ImGuiCol_SliderGrabActive] = {1, 0.78f, 0.15f, 1};  // yellow = chosen
    fresh.Colors[ImGuiCol_PopupBg] = {0.2f, 0.2f, 0.21f, 1};  // over the panels: lighter than them, not see-through
    fresh.ScaleAllSizes(s);
    fresh.FontScaleMain = s;
    ImGui::GetStyle() = fresh;
    scale = s;
    std::ofstream(std::string(editor_settings_folder()) + "scale.txt") << s;
}

// Default: pieces on the left, what is chosen and the game's numbers on the right, the time line below, the game
// in the middle. Each side shows only while one of its panels is open.
void default_layout(ImGuiID space) {
    ImGui::DockBuilderRemoveNode(space);
    ImGui::DockBuilderAddNode(space, ImGuiDockNodeFlags_DockSpace | ImGuiDockNodeFlags_PassthruCentralNode);
    ImGui::DockBuilderSetNodeSize(space, ImGui::GetMainViewport()->WorkSize);
    ImGuiID middle = space;
    const ImGuiID left = ImGui::DockBuilderSplitNode(middle, ImGuiDir_Left, 0.19f, nullptr, &middle);
    ImGuiID right = ImGui::DockBuilderSplitNode(middle, ImGuiDir_Right, 0.24f, nullptr, &middle);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(middle, ImGuiDir_Down, 0.1f, nullptr, &middle);
    const ImGuiID numbers = ImGui::DockBuilderSplitNode(right, ImGuiDir_Down, 0.6f, nullptr, &right);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[0], left);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[1], left);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[2], right);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[3], numbers);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[4], numbers);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[5], bottom);
    for (int i : {6, 7, 8}) ImGui::DockBuilderDockWindow(PANEL_NAMES[i], numbers);
    ImGui::DockBuilderFinish(space);
}

}  // namespace

void layout_menu() {
    static char name[48] = "";
    if (ui::menu("Organização padrão")) make_default = true;
    const std::vector<std::string> mine = saved_layouts();
    if (!mine.empty()) ui::separator("Minhas organizações");
    for (const std::string& n : mine)
        if (ImGui::MenuItem(n.c_str())) {
            std::ifstream in(layouts_folder() + n + ".ini");
            std::stringstream s;
            s << in.rdbuf();
            pending = panels_by_id(s.str());
        }
    ui::separator("Salvar a organização atual");
    ImGui::SetNextItemWidth(160 * scale);
    const bool enter = ImGui::InputTextWithHint("##nome", "nome", name, sizeof name, ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    if ((ui::button("Salvar") || enter) && name[0]) {
        std::string n = name;
        for (char& c : n)
            if (!std::isalnum((unsigned char)c) && c != ' ' && c != '-') c = '_';
        std::error_code e;
        std::filesystem::create_directories(layouts_folder(), e);
        std::ofstream(layouts_folder() + n + ".ini") << ImGui::SaveIniSettingsToMemory();
        name[0] = 0;
        ImGui::CloseCurrentPopup();
    }
    ui::separator("Tamanho dos painéis");
    float s = scale;
    ImGui::SetNextItemWidth(160 * scale);
    ImGui::SliderFloat("##escala", &s, 0.8f, 2.5f, "%.1fx");
    if (ImGui::IsItemDeactivatedAfterEdit()) pending_scale = s;
}

void layout_before_frame() {
    if (scale == 0) {
        float s = 1.3f;
        std::ifstream(std::string(editor_settings_folder()) + "scale.txt") >> s;
        set_scale(std::clamp(s, 0.8f, 2.5f));
    }
    if (pending_scale > 0) set_scale(pending_scale), pending_scale = 0;
    if (!pending.empty()) ImGui::LoadIniSettingsFromMemory(pending.c_str(), pending.size()), pending.clear();
}

void layout_frame() {
    const ImGuiID space = ImGui::GetID("editor_space");
    const ImGuiDockNode* node = ImGui::DockBuilderGetNode(space);
    static bool checked = false;  // a panel newer than the saved layout: joins Ajustes (as a tab), once
    if (make_default || !node || node->IsLeafNode()) {
        default_layout(space), make_default = false;
    } else if (!checked) {
        const ImGuiWindowSettings* old = ImGui::FindWindowSettingsByID(ImHashStr(PANEL_NAMES[3]));
        for (int i = 0; i < PANEL_COUNT && old && old->DockId; i++)
            if (!ImGui::FindWindowSettingsByID(ImHashStr(PANEL_NAMES[i]))) ImGui::DockBuilderDockWindow(PANEL_NAMES[i], old->DockId);
    }
    checked = true;
    ImGui::DockSpaceOverViewport(space, ImGui::GetMainViewport(), int(ImGuiDockNodeFlags_PassthruCentralNode) | int(ImGuiDockNodeFlags_NoCloseButton) | int(ImGuiDockNodeFlags_NoWindowMenuButton));
}
