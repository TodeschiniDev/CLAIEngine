// The owner's panels: the next steps (Claude keeps them up to date; he says if each test worked) and his notes, with
// pictures pasted, a button to copy all and one to call Claude; his ideas, apart, never sent.
#include "editor_icons.h"
#include "editor_ui.h"
#include "imgui.h"
#include "editor_ui_words.h"
#include <algorithm>
#include <set>

namespace {

const ImVec4 YELLOW{1, 0.78f, 0.15f, 1}, GREEN{0.45f, 0.8f, 0.45f, 1}, RED{1, 0.4f, 0.35f, 1};
std::string pasted;      // goes in at the cursor of the field pasted_in, in the next frame
ImGuiID pasted_in = 0;

int on_edit(ImGuiInputTextCallbackData* d) {
    if (d->EventFlag == ImGuiInputTextFlags_CallbackResize) {  // the field is as long as the text needs
        auto* text = static_cast<std::string*>(d->UserData);
        text->resize(size_t(d->BufTextLen));
        d->Buf = text->data();
    } else if (!pasted.empty() && d->ID == pasted_in) {
        d->InsertChars(d->CursorPos, pasted.c_str());
        pasted.clear();
    }
    return 0;
}

void colored(const ImVec4& color, const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::TextWrapped("%s", text);
    ImGui::PopStyleColor();
}

// The pictures of a text, small, one after the other; with the mouse over one, big.
void pictures(const std::string& text, const Notebook& n, Thumbnails& thumbs, float high) {
    const std::vector<int> all = images_in(text);
    for (size_t i = 0; i < all.size(); i++) {
        float w = 0, h = 0;
        void* picture = thumbs.file(n.image_path(all[i]), w, h);
        const float wide = picture ? std::min(high * w / h, high * 3) : high;
        if (i) next_if_fits(wide);
        if (!picture) {
            ImGui::Dummy({wide, high});
            continue;
        }
        const ImTextureRef shown{ImTextureID(intptr_t(picture))};
        ImGui::Image(shown, {wide, high});
        if (!ImGui::BeginItemTooltip()) continue;
        const ImVec2 room = ImGui::GetMainViewport()->Size;
        const float fit = std::min({1.0f, room.x * 0.7f / w, room.y * 0.7f / h});
        ImGui::Text("imagem %d", all[i]);
        ImGui::Image(shown, {w * fit, h * fit});
        ImGui::EndTooltip();
    }
}

// A text he writes: grows, wraps, takes pictures with Ctrl+V. high < 0: what is left of the panel, less that much.
bool field(const char* id, std::string& text, Notebook& n, float high) {
    bool changed = ImGui::InputTextMultiline(id, text.data(), text.capacity() + 1, {-1, high},
                                             ImGuiInputTextFlags_CallbackResize | ImGuiInputTextFlags_CallbackAlways | ImGuiInputTextFlags_WordWrap, on_edit, &text);
    if (ImGui::IsItemActive() && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_V))
        if (const std::string tag = n.paste_image(); !tag.empty()) pasted = tag, pasted_in = ImGui::GetItemID();
    return changed;
}

// Calling Claude, and how it stands.
void claude_part(Notebook& n) {
    const bool sent = n.sent(), listening = n.listening();
    ImGui::BeginDisabled(sent || n.empty());
    if (ui::button(ICON_SEND " Enviar ao Claude")) n.send();
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::TextColored(listening ? GREEN : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled), listening ? "ouvindo" : "ocupado ou fechado");
    ImGui::SameLine();
    help_mark("Manda para o Claude, na conversa aberta, tudo o que está nas Anotações e nas suas respostas dos Próximos passos.\n"
              "ouvindo: ele recebe na hora.\nocupado ou fechado: fica guardado e ele lê quando voltar a ouvir. O app do Claude precisa estar aberto.");
    if (sent && !listening) colored(YELLOW, "Enviado: ele lê assim que voltar a ouvir.");
    if (!n.reply.empty()) colored(GREEN, ("Claude: " + n.reply).c_str());
    if (const std::string e = n.error(); !e.empty()) colored(RED, e.c_str());
}

void one_step(const Step& s, Notebook& n, Thumbnails& thumbs) {
    static const char* const ICONS[] = {"", ICON_TODO, ICON_NOW, ICON_DONE, ICON_HELP, ICON_TODO, ""};
    static std::set<std::string> writing;  // the steps whose note is open
    const auto found = n.answers.find(s.text);
    const Answer said = found == n.answers.end() ? Answer{} : found->second;
    const bool yellow = s.kind == Step::now || s.kind == Step::question, good = s.kind == Step::done || said.worked;
    ImGui::PushStyleColor(ImGuiCol_Text, good ? GREEN : yellow ? YELLOW : ImGui::GetStyleColorVec4(ImGuiCol_Text));
    ImGui::TextUnformatted(good ? ICON_DONE : ICONS[s.kind]);
    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::TextWrapped("%s", s.text.c_str());
    ImGui::PopStyleColor();
    if (!s.detail.empty()) note(s.detail.c_str());
    if (s.kind != Step::done) {
        if (s.kind == Step::test) {
            if (ImGui::SmallButton(said.worked ? "Desmarcar" : "Deu certo")) n.answers[s.text].worked = !said.worked, n.save_answers();
            ImGui::SameLine();
        }
        const bool open = writing.count(s.text) || !said.note.empty();
        if (!open && ImGui::SmallButton(s.kind == Step::question ? "Responder" : "Anotar")) writing.insert(s.text), ImGui::SetKeyboardFocusHere();
        if (open) {
            ImGui::NewLine();
            Answer& a = n.answers[s.text];
            if (field("##nota", a.note, n, ImGui::GetTextLineHeight() * 4.5f)) n.save_answers(), writing.insert(s.text);
            pictures(a.note, n, thumbs, ImGui::GetTextLineHeight() * 4);
        }
    }
    ImGui::EndGroup();
    ImGui::Spacing();
}

}  // namespace

void steps_panel(Notebook& n, Thumbnails& thumbs) {
    if (!ImGui::IsAnyItemActive()) n.refresh();
    claude_part(n);
    if (n.steps.empty()) return note("Nada planejado ainda.");
    bool open = true, group = true, inside = false;  // inside: under an open group (its sections a step to the right)
    for (size_t i = 0; i < n.steps.size(); i++) {
        const Step& s = n.steps[i];
        ImGui::PushID(int(i));
        if (s.kind == Step::group) {  // a big block of plans (Primeiro gameflow, Geração de terreno): opens and closes whole
            if (inside) ImGui::Unindent();
            ImGui::PushStyleColor(ImGuiCol_Header, ImVec4{0.85f, 0.62f, 0.1f, 0.55f});
            group = open = ImGui::CollapsingHeader(s.text.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
            ImGui::PopStyleColor();
            if ((inside = group)) ImGui::Indent();
            if (open && !s.detail.empty()) note(s.detail.c_str());
        } else if (s.kind == Step::section) {
            open = group && ImGui::CollapsingHeader(s.text.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
            if (open && !s.detail.empty()) note(s.detail.c_str());
        } else if (open) {
            one_step(s, n, thumbs);
        }
        ImGui::PopID();
    }
    if (inside) ImGui::Unindent();
}

void notes_panel(Notebook& n, Thumbnails& thumbs) {
    static double copied = -10;
    if (!ImGui::IsAnyItemActive()) n.refresh();  // never under his typing
    ImGui::BeginDisabled(n.empty());
    if (ui::button(ICON_COPY " Copiar tudo")) ImGui::SetClipboardText(n.everything().c_str()), copied = ImGui::GetTime();
    ImGui::EndDisabled();
    ImGui::SameLine();
    help_mark("Copia as anotações e as suas respostas dos Próximos passos.\n\n"
              "Imagem: copie (Win+Shift+S) e aperte Ctrl+V no texto. Entra uma marca como [imagem 1] e a foto aparece embaixo; apague a marca para tirar.");
    if (ImGui::GetTime() - copied < 2) ImGui::SameLine(), ui::text("Copiado");
    claude_part(n);
    const float high = images_in(n.notes.text).empty() ? 0 : ImGui::GetTextLineHeight() * 5;
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();  // open it and type
    if (field("##notas", n.notes.text, n, high > 0 ? -high - ImGui::GetStyle().ItemSpacing.y : -1)) n.notes.save();
    if (high > 0) pictures(n.notes.text, n, thumbs, high);
}

// Ideas not decided yet, so they are not forgotten (owner 17/12/2026): only his, Claude does not read them.
void ideas_panel(Notebook& n, Thumbnails& thumbs) {
    if (!ImGui::IsAnyItemActive()) n.refresh();
    note("Só para você: não vai para o Claude. Salva sozinho.");
    if (!n.ideas.error.empty()) colored(RED, n.ideas.error.c_str());
    const float high = images_in(n.ideas.text).empty() ? 0 : ImGui::GetTextLineHeight() * 5;
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    if (field("##ideias", n.ideas.text, n, high > 0 ? -high - ImGui::GetStyle().ItemSpacing.y : -1)) n.ideas.save();
    if (high > 0) pictures(n.ideas.text, n, thumbs, high);
}
