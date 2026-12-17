// The Ajustes do jogo panel: the numbers the game declared with tunable{}, in closed sections, as sliders; the time line. Each change
// goes out as "tune NAME value" (valid at once, saved in game/tuning.lua).
#include "editor_icons.h"
#include "editor_ui.h"
#include "imgui.h"
#include "editor_ui_words.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>

namespace {

// The poses playing now (objects' value "pose"): their numbers are the ones shown (tunable pose=).
std::vector<std::string> poses_now(const World& w) {
    std::vector<std::string> out;
    for (const Object& o : w.state.objects)
        if (auto v = o.values.find("pose"); v != o.values.end() && v->second.text && !v->second.str.empty()) out.push_back(v->second.str);
    return out;
}

float number_now(const World& w, const Tunable& t) {
    auto it = w.tuning.find(t.name);
    return it == w.tuning.end() || it->second.text ? float(t.value) : float(it->second.number);
}
bool changed(const World& w, const Tunable& t) { return std::fabs(number_now(w, t) - float(t.value)) > 1e-6f; }

const ImVec4 YOURS{1, 0.78f, 0.15f, 1};  // yellow = not the default

// One number: its name (yellow and with a button back to the default when changed), the slider below.
void slider(const World& w, const Tunable& t, std::vector<std::string>& commands) {
    float v = number_now(w, t);
    ImGui::PushID(t.name.c_str());
    const bool yours = changed(w, t);
    if (yours) {
        if (ImGui::SmallButton(ICON_UNDO)) commands.push_back("tune_reset " + t.name);
        ImGui::SetItemTooltip("Voltar ao padrão: %g", t.value);
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, YOURS);
    }
    ImGui::TextWrapped("%s", words::say(t.text).c_str());
    words::said(t.text);
    if (yours) ImGui::PopStyleColor();
    const char* format = t.max - t.min <= 2 ? "%.2f" : t.max - t.min <= 20 ? "%.1f" : "%.0f";
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::SliderFloat("##v", &v, float(t.min), float(t.max), format)) {
        char b[64];
        std::snprintf(b, sizeof b, " %.4g", double(v));
        commands.push_back("tune " + t.name + b);
    }
    ImGui::SetItemTooltip("Padrão: %g. Ctrl+clique: digitar.", t.value);
    ImGui::PopID();
}

using Numbers = std::vector<const Tunable*>;

// A closed section; opens with a click. A yellow dot: something in it is not the default.
bool section(const World& w, const std::string& name, const std::string& id, const Numbers& in, bool top) {
    const bool yours = std::any_of(in.begin(), in.end(), [&](const Tunable* t) { return changed(w, *t); });
    if (yours) ImGui::PushStyleColor(ImGuiCol_Text, YOURS);
    const std::string label = words::say(name) + "###" + id;
    const bool open = top ? ImGui::CollapsingHeader(label.c_str()) : ImGui::TreeNodeEx(label.c_str(), ImGuiTreeNodeFlags_SpanAvailWidth);
    words::said(name);
    if (yours) ImGui::PopStyleColor();
    return open;
}

// The numbers by section ("Jogador: tiro" = Tiro inside Jogador), all closed at first.
void sections(const World& w, const Numbers& all, std::vector<std::string>& commands) {
    std::vector<std::pair<std::string, std::vector<std::pair<std::string, Numbers>>>> tree;  // in the game's order
    for (const Tunable* t : all) {
        const size_t cut = t->group.find(": ");
        const std::string above = t->group.substr(0, cut);
        std::string below = cut == std::string::npos ? "" : t->group.substr(cut + 2);
        if (!below.empty()) below[0] = char(std::toupper((unsigned char)below[0]));
        auto a = std::find_if(tree.begin(), tree.end(), [&](const auto& x) { return x.first == above; });
        if (a == tree.end()) a = tree.insert(tree.end(), {above, {}});
        auto b = std::find_if(a->second.begin(), a->second.end(), [&](const auto& x) { return x.first == below; });
        if (b == a->second.end()) b = a->second.insert(a->second.end(), {below, {}});
        b->second.push_back(t);
    }
    for (const auto& [name, parts] : tree) {
        Numbers inside;
        for (const auto& p : parts) inside.insert(inside.end(), p.second.begin(), p.second.end());
        if (!section(w, name, name, inside, true)) continue;
        ImGui::Indent(6);
        for (const auto& [part, numbers] : parts) {
            const bool own = !part.empty();
            if (own && !section(w, part, name + part, numbers, false)) continue;
            for (const Tunable* t : numbers) slider(w, *t, commands);
            if (own) ImGui::TreePop();
        }
        ImGui::Unindent(6);
    }
}

std::string plain(std::string s) {
    for (char& c : s) c = char(std::tolower((unsigned char)c));
    return s;
}

// "Gravar teste" (recorded_test.h): this match, what should happen, a name. The game's tests play it again.
void record_box(std::vector<std::string>& commands) {
    if (ui::button(ICON_RING " Gravar teste")) ImGui::OpenPopup("gravar");
    ImGui::SameLine();
    help_mark("Aperte F9 (começa de novo), faça a coisa jogando, abra o editor e grave.\n"
              "Para terminar antes, volte a Linha do tempo até o quadro certo: o teste acaba ali.\n"
              "Teste: os testes do jogo repetem a sua partida a cada entrega e conferem se termina igual.\n"
              "Problema: é só para o Claude ver o que deu errado; mande pelo Enviar ao Claude.");
    if (!ImGui::BeginPopup("gravar")) return;
    static char name[48] = "", says[160] = "";
    static bool problem = false;
    ImGui::Checkbox("##problema", &problem);
    ImGui::SameLine();
    ui::text("É um problema para o Claude ver (não um teste)");
    ui::text(problem ? "O que deu errado?" : "O que deve acontecer?");
    ImGui::SetNextItemWidth(320);
    ImGui::InputTextWithHint("##says", "ex.: tiro no poste apaga a luz", says, sizeof says);
    ui::text("Nome curto (sem acento nem espaço)");
    ImGui::SetNextItemWidth(320);
    ImGui::InputTextWithHint("##name", "ex.: poste_apaga", name, sizeof name);
    if (ui::button("Gravar") && name[0]) {
        commands.push_back(std::string(problem ? "record_problem " : "record_test ") + name + " " + says);
        name[0] = says[0] = 0;
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

}  // namespace

// Back in time: the last seconds played, frame by frame, and the same moves again with the numbers changed.
void time_panel(const Editor::TimeBar& t, std::vector<std::string>& commands) {
    const bool any = t.last > t.first;
    record_box(commands);
    if (icon_button(ICON_BACK, "Quadro anterior", false, any)) commands.push_back("rewind " + std::to_string(t.now > t.first ? t.now - 1 : t.first));
    ImGui::SameLine();
    if (icon_button(t.watching ? ICON_PAUSE : ICON_LOOP, t.watching ? "Parar" : "Repetir esta animação sem parar.\nMude os ajustes enquanto ela roda e veja na hora.", t.watching, any))
        commands.push_back("watch");
    ImGui::SameLine();
    if (icon_button(ICON_AHEAD, "Próximo quadro", false, any)) commands.push_back("rewind " + std::to_string(std::min(t.last, t.now + 1)));
    ImGui::SameLine();
    if (icon_button(ICON_SLOW, "Câmera lenta", t.slow, any)) commands.push_back("watch_slow");
    ImGui::SameLine();
    if (icon_button(ICON_AGAIN, "Simular de novo deste quadro até o fim: os mesmos comandos, com os ajustes de agora", false, any)) commands.push_back("redo");
    ImGui::SameLine();
    if (!any) return note("Jogue um pouco (Tab): os últimos 5 segundos ficam aqui.");
    int frame = int(t.now - t.first);
    char left[24] = "agora";
    if (t.last > t.now) std::snprintf(left, sizeof left, "-%.2f s", double(t.last - t.now) / 60);
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::SliderInt("##time", &frame, 0, int(t.last - t.first), left)) commands.push_back("rewind " + std::to_string(t.first + frame));
}

// The numbers of the animation on the frame shown (time line stopped there): of one behavior, or of all ("").
bool pose_numbers(const Editor& e, const World& w, const std::string& behavior, std::vector<std::string>& commands) {
    if (!e.time.back) return false;
    const std::vector<std::string> poses = poses_now(w);
    bool any = false;
    for (const Tunable& t : w.tunables) {
        if (t.pose.empty() || (!behavior.empty() && t.behavior != behavior)) continue;
        if (std::find(poses.begin(), poses.end(), t.pose) == poses.end()) continue;
        if (!any) ui::separator("Animação deste quadro");
        any = true;
        slider(w, t, commands);
    }
    if (any) ImGui::Separator();
    return any;
}

void tuning_panel(const Editor& e, const World& w, std::vector<std::string>& commands) {
    if (w.tunables.empty()) return note("Este jogo não tem ajustes.");
    static char filter[64] = "";
    ImGui::SetNextItemWidth(-2 * ImGui::GetFrameHeightWithSpacing() - 2 * ImGui::GetStyle().ItemSpacing.x);
    ImGui::InputTextWithHint("##busca", ICON_SEARCH " buscar", filter, sizeof filter);
    ImGui::SameLine();
    const bool any = std::any_of(w.tunables.begin(), w.tunables.end(), [&](const Tunable& t) { return changed(w, t); });
    if (icon_button(ICON_UNDO, "Voltar tudo ao padrão", false, any)) ImGui::OpenPopup("tudo");
    if (ImGui::BeginPopup("tudo")) {
        if (ui::button("Voltar todos os ajustes ao padrão")) commands.push_back("tune_reset_all"), ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::SameLine();
    help_mark("Vale na hora. Amarelo: diferente do padrão.\nCtrl+clique num soldado ou no jogador, na cena, mostra só os ajustes dele.\n"
              "Os números de uma animação aparecem com a Linha do tempo parada num quadro dela.");
    const std::string want = plain(filter);
    Numbers rest;
    for (const Tunable& t : w.tunables)
        if (t.pose.empty() && (want.empty() || plain(t.group + " " + t.text + " " + words::say(t.text)).find(want) != std::string::npos)) rest.push_back(&t);
    if (!ImGui::BeginChild("##ajustes")) return ImGui::EndChild();
    pose_numbers(e, w, "", commands);
    if (want.empty()) sections(w, rest, commands);
    else
        for (const Tunable* t : rest) ImGui::TextDisabled("%s", t->group.c_str()), slider(w, *t, commands);
    ImGui::EndChild();
}

void inspect_window(Editor& e, const World& w, std::vector<std::string>& commands) {
    const Object* o = nullptr;
    for (const Object& k : w.state.objects)
        if (!e.inspected.empty() && k.name == e.inspected) o = &k;
    if (!o) return e.inspected.clear();
    bool open = true;
    const bool point = e.inspected_point >= 0;
    const std::string title = (o->behavior == "player" ? std::string("Jogador") : o->name) + (point ? ": patrulha" : "") +
                              "###inspect_" + o->name + (point ? "_point" : "");
    // Next to the mouse, always inside the game's window (never a window of its own outside it).
    const ImGuiViewport* view = ImGui::GetMainViewport();
    const float width = 360 * ImGui::GetStyle().FontScaleMain, tall = view->WorkSize.y * (point ? 0.2f : 0.6f);
    const float x = std::clamp(ImGui::GetMousePos().x + 24, view->WorkPos.x, view->WorkPos.x + view->WorkSize.x - width);
    const float y = std::clamp(ImGui::GetMousePos().y - 40, view->WorkPos.y, view->WorkPos.y + view->WorkSize.y - tall);
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Appearing);
    ImGui::SetNextWindowSize(ImVec2(width, tall), ImGuiCond_Appearing);
    if (ImGui::Begin(title.c_str(), &open, ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse)) {
        const Patrol* route = e.edits.patrol(o->name);
        if (route && e.inspected_point >= 0 && e.inspected_point < int(route->points.size())) {  // a point: the route only
            ImGui::SeparatorText(("Ponto " + std::to_string(e.inspected_point + 1) + " de " + std::to_string(route->points.size())).c_str());
            static float wait = 0;  // seconds standing at the point, looking around
            if (!ImGui::IsAnyItemActive()) wait = float(route->points[size_t(e.inspected_point)].wait);
            ImGui::SliderFloat(fit_label("Espera (s)").c_str(), &wait, 0, 30, "%.0f");
            if (ImGui::IsItemDeactivatedAfterEdit())
                commands.push_back("patrol_wait " + route->name + " " + std::to_string(e.inspected_point) + " " + std::to_string(wait));
        } else {
            auto status = o->values.find("status");  // what it is doing now (the game writes it; paused in the editor)
            if (status != o->values.end() && status->second.text) {
                ui::separator("Agora");
                ImGui::TextWrapped("%s", status->second.str.c_str());
            }
            const bool posing = pose_numbers(e, w, o->behavior, commands);
            Numbers mine;
            for (const Tunable& t : w.tunables)
                if (t.behavior == o->behavior && t.pose.empty()) mine.push_back(&t);
            if (mine.empty() && !posing) note("Nada a ajustar neste personagem.");
            else if (o->behavior != "player") note("Vale para todos os soldados.");
            sections(w, mine, commands);
        }
    }
    ImGui::End();
    if (!open) e.inspected.clear(), e.inspected_point = -1;
}
