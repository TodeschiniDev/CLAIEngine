#include "editor_ui_layout.h"
#include "editor_icons.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

const char* const PANEL_NAMES[PANEL_COUNT] = {"Ferramentas", "Peças", "Propriedades", "Arquétipos", "Ajuda", "Objetos", "Ajustes do jogo"};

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
    fresh.ScaleAllSizes(s);
    fresh.FontScaleMain = s;
    ImGui::GetStyle() = fresh;
    scale = s;
    std::ofstream(std::string(editor_settings_folder()) + "scale.txt") << s;
}

// Default: tools on top, pieces on the left, properties on the right, help at the bottom, the game in the middle.
void default_layout(ImGuiID space) {
    ImGui::DockBuilderRemoveNode(space);
    ImGui::DockBuilderAddNode(space, ImGuiDockNodeFlags_DockSpace | ImGuiDockNodeFlags_PassthruCentralNode);
    ImGui::DockBuilderSetNodeSize(space, ImGui::GetMainViewport()->WorkSize);
    ImGuiID middle = space;
    const ImGuiID top = ImGui::DockBuilderSplitNode(middle, ImGuiDir_Up, 0.07f, nullptr, &middle);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(middle, ImGuiDir_Down, 0.08f, nullptr, &middle);
    const ImGuiID left = ImGui::DockBuilderSplitNode(middle, ImGuiDir_Left, 0.2f, nullptr, &middle);
    const ImGuiID right = ImGui::DockBuilderSplitNode(middle, ImGuiDir_Right, 0.27f, nullptr, &middle);
    ImGuiID pieces = left;
    const ImGuiID objects = ImGui::DockBuilderSplitNode(pieces, ImGuiDir_Down, 0.35f, nullptr, &pieces);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[0], top);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[1], pieces);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[5], objects);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[2], right);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[3], right);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[6], right);
    ImGui::DockBuilderDockWindow(PANEL_NAMES[4], bottom);
    for (ImGuiID n : {top, bottom})
        if (ImGuiDockNode* node = ImGui::DockBuilderGetNode(n)) node->LocalFlags |= ImGuiDockNodeFlags_AutoHideTabBar;
    ImGui::DockBuilderFinish(space);
}

void layout_menu(bool shown[]) {
    static char name[48] = "";
    if (ImGui::BeginMenu(ICON_LAYOUT " Layout")) {
        if (ImGui::MenuItem("Voltar ao padrão")) make_default = true;
        const std::vector<std::string> mine = saved_layouts();
        if (!mine.empty()) ImGui::SeparatorText("Salvos");
        for (const std::string& n : mine)
            if (ImGui::MenuItem(n.c_str())) {
                std::ifstream in(layouts_folder() + n + ".ini");
                std::stringstream s;
                s << in.rdbuf();
                pending = s.str();
            }
        ImGui::SeparatorText("Salvar o de agora como");
        ImGui::SetNextItemWidth(160 * scale);
        const bool enter = ImGui::InputTextWithHint("##nome", "nome", name, sizeof name, ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if ((ImGui::Button("Salvar") || enter) && name[0]) {
            std::string n = name;
            for (char& c : n)
                if (!std::isalnum((unsigned char)c) && c != ' ' && c != '-') c = '_';
            std::error_code e;
            std::filesystem::create_directories(layouts_folder(), e);
            std::ofstream(layouts_folder() + n + ".ini") << ImGui::SaveIniSettingsToMemory();
            name[0] = 0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SeparatorText("Tamanho dos painéis");
        float s = scale;
        ImGui::SetNextItemWidth(160 * scale);
        ImGui::SliderFloat("##escala", &s, 0.8f, 2.5f, "%.1fx");
        if (ImGui::IsItemDeactivatedAfterEdit()) pending_scale = s;
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu(ICON_EYE " Janelas")) {
        for (int i = 0; i < PANEL_COUNT; i++) ImGui::MenuItem(PANEL_NAMES[i], nullptr, &shown[i]);
        ImGui::EndMenu();
    }
}

}  // namespace

void layout_before_frame() {
    if (scale == 0) {
        float s = 1.3f;
        std::ifstream(std::string(editor_settings_folder()) + "scale.txt") >> s;
        set_scale(std::clamp(s, 0.8f, 2.5f));
    }
    if (pending_scale > 0) set_scale(pending_scale), pending_scale = 0;
    if (!pending.empty()) ImGui::LoadIniSettingsFromMemory(pending.c_str(), pending.size()), pending.clear();
}

void layout_frame(bool shown[]) {
    if (ImGui::BeginMainMenuBar()) {
        layout_menu(shown);
        ImGui::TextDisabled("   Tab: volta ao jogo   F1: esconde os painéis");
        ImGui::EndMainMenuBar();
    }
    const ImGuiID space = ImGui::GetID("editor_space");
    const ImGuiDockNode* node = ImGui::DockBuilderGetNode(space);
    static bool checked = false;  // a panel newer than the saved layout: joins Pecas (as a tab), once
    if (make_default || !node || node->IsLeafNode()) {
        default_layout(space), make_default = false;
    } else if (!checked) {
        const ImGuiWindowSettings* pieces = ImGui::FindWindowSettingsByID(ImHashStr(PANEL_NAMES[1]));
        for (int i = 0; i < PANEL_COUNT && pieces && pieces->DockId; i++)
            if (!ImGui::FindWindowSettingsByID(ImHashStr(PANEL_NAMES[i]))) ImGui::DockBuilderDockWindow(PANEL_NAMES[i], pieces->DockId);
    }
    checked = true;
    ImGui::DockSpaceOverViewport(space, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);
}
