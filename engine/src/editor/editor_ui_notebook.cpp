// The owner's panels: the next steps (Claude keeps them up to date) and his notes, with a button to copy all.
#include "editor_icons.h"
#include "editor_ui.h"
#include "imgui.h"

namespace {

int grow(ImGuiInputTextCallbackData* d) {  // the field is as long as the text needs
    if (d->EventFlag != ImGuiInputTextFlags_CallbackResize) return 0;
    auto* text = static_cast<std::string*>(d->UserData);
    text->resize(size_t(d->BufTextLen));
    d->Buf = text->data();
    return 0;
}

}  // namespace

void steps_panel(Notebook& n) {
    n.refresh();
    if (n.steps.empty()) return note("Nada planejado ainda.");
    static const char* const ICONS[] = {"", ICON_TODO, ICON_NOW, ICON_DONE, ICON_HELP};
    static const ImVec4 YELLOW{1, 0.78f, 0.15f, 1}, GREEN{0.45f, 0.8f, 0.45f, 1};
    bool open = true;
    for (size_t i = 0; i < n.steps.size(); i++) {
        const Step& s = n.steps[i];
        ImGui::PushID(int(i));
        if (s.kind == Step::section) {
            open = ImGui::CollapsingHeader(s.text.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
            if (open && !s.detail.empty()) note(s.detail.c_str());
        } else if (open) {
            const bool yellow = s.kind == Step::now || s.kind == Step::question;
            ImGui::PushStyleColor(ImGuiCol_Text, yellow ? YELLOW : s.kind == Step::done ? GREEN : ImGui::GetStyleColorVec4(ImGuiCol_Text));
            ImGui::TextUnformatted(ICONS[s.kind]);
            ImGui::SameLine();
            ImGui::BeginGroup();
            ImGui::TextWrapped("%s", s.text.c_str());
            ImGui::PopStyleColor();
            if (!s.detail.empty()) note(s.detail.c_str());
            ImGui::EndGroup();
            ImGui::Spacing();
        }
        ImGui::PopID();
    }
}

void notes_panel(Notebook& n) {
    static double copied = -10;
    if (!ImGui::IsAnyItemActive()) n.refresh();  // never under his typing
    ImGui::BeginDisabled(n.notes.empty());
    if (ImGui::Button(ICON_COPY " Copiar tudo")) ImGui::SetClipboardText(n.notes.c_str()), copied = ImGui::GetTime();
    ImGui::EndDisabled();
    if (ImGui::GetTime() - copied < 2) ImGui::SameLine(), ImGui::TextUnformatted("Copiado");
    if (!n.error.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4{1, 0.4f, 0.35f, 1});
        ImGui::TextWrapped("%s", n.error.c_str());
        ImGui::PopStyleColor();
    }
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();  // open it and type
    if (ImGui::InputTextMultiline("##notas", n.notes.data(), n.notes.capacity() + 1, {-1, -1},
                                  ImGuiInputTextFlags_CallbackResize | ImGuiInputTextFlags_WordWrap, grow, &n.notes))
        n.save();
}
