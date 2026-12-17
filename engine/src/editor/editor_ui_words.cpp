#include "editor_ui_words.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "notebook.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <sstream>
#include <utility>
#include <vector>

namespace {

struct Under {  // a text under the mouse
    std::string text;
    ImVec2 from, to;
    ImGuiViewport* view;
};

struct Asked {  // in the box: the original and what he is writing
    std::string text;
    char his[1024];
};

std::map<std::string, std::string> his;  // original -> his
KeptText file;
std::vector<Under> now, last;  // being gathered in this frame; of the last whole one
std::vector<Asked> box;
bool fresh = false;  // the box has just been asked for

struct Parts {
    std::string icon, text, id;
};

Parts parts(const std::string& s) {
    Parts p;
    const size_t icon = s.size() > 4 && (unsigned char)s[0] == 0xEE && s[3] == ' ' ? 4 : 0, id = std::min(s.find("##"), s.size());
    p.icon = s.substr(0, icon), p.text = s.substr(icon, id - icon), p.id = s.substr(id);
    return p;
}

std::string one_line(const std::string& s) {
    std::string out;
    for (char c : s) out += c == '\n' ? std::string("\\n") : std::string(1, c);
    return out;
}

std::string lines(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] == '\\' && i + 1 < s.size() && s[i + 1] == 'n') out += '\n', i++;
        else out += s[i];
    return out;
}

void read() {
    his.clear();
    std::istringstream in(file.text);
    std::string original;
    for (std::string line; std::getline(in, line);) {
        if (line.rfind("= ", 0) == 0) original = lines(line.substr(2));
        else if (line.rfind("> ", 0) == 0 && !original.empty()) his[original] = lines(line.substr(2)), original.clear();
    }
}

}  // namespace

void words::open(const std::string& path) {
    file = {}, file.path = path;
    file.refresh(), read();
}

void words::refresh() {
    if (file.refresh()) read();
}

std::string words::say(const std::string& text) {
    if (his.empty()) return text;
    const Parts p = parts(text);
    const auto found = his.find(p.text);
    return found == his.end() ? text : p.icon + found->second + p.id;
}

std::string words::label(const std::string& text) {
    const std::string shown = say(text);
    if (shown == text) return text;
    const Parts p = parts(text);
    return p.id.rfind("###", 0) == 0 ? shown : shown.substr(0, shown.size() - p.id.size()) + "###" + text;
}

void words::said(const std::string& text) {
    const ImGuiContext& g = *ImGui::GetCurrentContext();
    const ImRect r = g.LastItemData.Rect;
    if (!r.Contains(g.IO.MousePos) || !g.HoveredWindow || g.HoveredWindow->RootWindow != g.CurrentWindow->RootWindow) return;
    const std::string plain = parts(text).text;
    if (plain.find_first_not_of(" ") == std::string::npos || std::any_of(now.begin(), now.end(), [&](const Under& u) { return u.text == plain; })) return;
    now.push_back({plain, r.Min, r.Max, g.CurrentWindow->Viewport});
}

void words::ask(const std::string& text) {
    Asked a{parts(text).text, ""};
    std::snprintf(a.his, sizeof a.his, "%s", say(a.text).c_str());
    box.push_back(a), fresh = true;
}

bool words::click() {
    if (last.empty()) return false;
    box.clear();
    for (const Under& u : last) ask(u.text);
    return true;
}

void words::change(const std::string& text, const std::string& mine) {
    if (mine.empty() || mine == text) his.erase(text);
    else his[text] = mine;
    file.text = "Textos do editor trocados pelo dono (Ctrl + clique): \"=\" o original, \">\" o dele.\n";
    for (const auto& [original, t] : his) file.text += "= " + one_line(original) + "\n> " + one_line(t) + "\n";
    file.save();
}

void words::frame() {
    const ImGuiIO& io = ImGui::GetIO();
    if (io.KeyCtrl && !io.WantTextInput)
        for (const Under& u : now) ImGui::GetForegroundDrawList(u.view)->AddRect({u.from.x - 2, u.from.y - 2}, {u.to.x + 2, u.to.y + 2}, IM_COL32(255, 200, 40, 255), 3.0f, 0, 2.0f);
    last = std::exchange(now, {});
    if (box.empty()) return;
    const float wide = 380 * ImGui::GetStyle().FontScaleMain;
    const ImGuiViewport* view = ImGui::GetMainViewport();
    if (fresh) {
        const ImVec2 at{std::clamp(io.MousePos.x + 16, view->WorkPos.x, view->WorkPos.x + std::max(0.0f, view->WorkSize.x - wide - 40)),
                        std::clamp(io.MousePos.y + 16, view->WorkPos.y, view->WorkPos.y + view->WorkSize.y * 0.6f)};
        ImGui::SetNextWindowPos(at), ImGui::SetNextWindowFocus();
    }
    bool open = true, save = false;
    if (ImGui::Begin("Trocar o texto###trocar_texto", &open, ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize)) {
        for (size_t i = 0; i < box.size(); i++) {
            ImGui::PushID(int(i));
            ImGui::PushTextWrapPos(wide);
            ImGui::TextDisabled("Original: %s", box[i].text.c_str());
            ImGui::PopTextWrapPos();
            if (fresh && i == 0) ImGui::SetKeyboardFocusHere();
            ImGui::SetNextItemWidth(wide);
            if (box[i].text.size() > 45 || box[i].text.find('\n') != std::string::npos)
                ImGui::InputTextMultiline("##novo", box[i].his, sizeof box[i].his, {wide, ImGui::GetTextLineHeight() * 4.5f}, ImGuiInputTextFlags_WordWrap);
            else if (ImGui::InputText("##novo", box[i].his, sizeof box[i].his, ImGuiInputTextFlags_EnterReturnsTrue)) save = true;
            ImGui::PopID();
        }
        fresh = false;
        if (ImGui::Button("Salvar")) save = true;
        ImGui::SameLine();
        if (ImGui::Button("Voltar ao original")) {
            for (Asked& a : box) std::snprintf(a.his, sizeof a.his, "%s", a.text.c_str());
            save = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancelar")) open = false;
        if (!file.error.empty()) ImGui::TextWrapped("%s", file.error.c_str());
    }
    ImGui::End();
    if (save)
        for (const Asked& a : box) change(a.text, a.his);
    if (!open || (save && file.error.empty())) box.clear();
}

bool ui::button(const std::string& text) {
    const bool r = ImGui::Button(words::label(text).c_str());
    return words::said(text), r;
}
bool ui::small_button(const std::string& text) {
    const bool r = ImGui::SmallButton(words::label(text).c_str());
    return words::said(text), r;
}
bool ui::checkbox(const std::string& text, bool* on) {
    const bool r = ImGui::Checkbox(words::label(text).c_str(), on);
    return words::said(text), r;
}
bool ui::radio(const std::string& text, bool on) {
    const bool r = ImGui::RadioButton(words::label(text).c_str(), on);
    return words::said(text), r;
}
bool ui::menu(const std::string& text, const char* key) {
    const bool r = ImGui::MenuItem(words::label(text).c_str(), key);
    return words::said(text), r;
}
bool ui::header(const std::string& text) {
    const bool r = ImGui::CollapsingHeader(words::label(text).c_str());
    return words::said(text), r;
}
void ui::separator(const std::string& text) { ImGui::SeparatorText(words::say(text).c_str()), words::said(text); }
void ui::text(const std::string& text) { ImGui::TextUnformatted(words::say(text).c_str()), words::said(text); }
void ui::tip(const std::string& text) { ImGui::SetItemTooltip("%s", words::say(text).c_str()), words::said(text); }
bool ui::begin(const std::string& title, const std::string& id, bool* open) {
    const bool r = ImGui::Begin((words::say(title) + id).c_str(), open);
    return words::said(title), r;
}
