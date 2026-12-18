// The top bar: only icons (each says what it is with the mouse over it), the help window ("?") and the last message.
#include "editor_icons.h"
#include "editor_ui.h"
#include "editor_ui_layout.h"
#include "imgui.h"
#include "editor_ui_words.h"
#include "imgui_internal.h"
#include <algorithm>
#include <string>
#include <vector>

namespace {

const char* const TOOL_NAMES[] = {"Selecionar", "Colocar peças", "Esculpir o terreno", "Estradas", "Patrulhas", "Pintar paredes", "Muros e cercas", "Invasão: entradas e borda"};
const char* const TOOL_ICONS[] = {ICON_PICK, ICON_PLACE, ICON_MOUNTAIN, ICON_ROAD, ICON_PATROL, ICON_PAINT, ICON_FENCE, ICON_INVADE};

struct Line {
    const char *keys, *does;
};

const std::vector<Line>& lines_of(Tool t) {
    static const std::vector<Line> LINES[] = {
        {{"Clique", "escolhe uma peça, ou o prédio inteiro de que ela faz parte"},
         {"Clique duplo", "entra no prédio: escolhe só aquela peça (clicar fora sai)"},
         {"Arrastar", "numa peça: move; do chão vazio: escolhe tudo no retângulo"},
         {"M", "traz o que está escolhido para onde o mouse aponta"},
         {"B ou End", "assenta no chão (ou no que estiver embaixo); um prédio desce inteiro"},
         {"Alt + arrastar", "sem grudar nas peças vizinhas"},
         {"Shift + clique", "junta ou tira da escolha"},
         {"Shift + arrastar", "retângulo em qualquer lugar, somando à escolha"},
         {"Ctrl+A", "escolhe tudo"},
         {"Setas e anel", "movem e giram: vermelha x, verde altura, azul z"},
         {"Q / E", "gira"},
         {"Page Up / Down", "sobe e desce um andar (prédio: 25 cm)"},
         {"F", "leva a câmera até ela"},
         {"Ctrl+D", "duplica ao lado"},
         {"Delete", "apaga"},
         {"Ctrl+clique", "num soldado ou no jogador: o que ele faz e os ajustes dele"}},
        {{"Peças", "escolha uma: ela passa a seguir o mouse"},
         {"Clique", "põe no chão ou em cima de outra peça"},
         {"Segurar e arrastar", "gira a peça para o lado do mouse; solte para pôr"},
         {"Q / E", "gira antes de pôr"},
         {"Page Up / Down", "sobe e desce um andar"},
         {"Esc", "solta a peça"}},
        {{"Segurar o clique", "esculpe"},
         {"Aplainar", "deixa tudo na altura onde o clique começou"},
         {"Machado", "tira árvores e pedras da área; a árvore traz de volta"},
         {"Ctrl+Z", "desfaz a última pincelada inteira"}},
        {{"Clique no chão", "põe um ponto no fim da estrada (no meio, se clicar sobre ela)"},
         {"Arrastar ponto", "move; ele gruda em pontos, em estradas e em ângulos de 15°"},
         {"Alt", "sem grudar"},
         {"Bolinhas rosa", "mudam a curva"},
         {"Clique direito", "tira o ponto; com Shift, a estrada inteira"},
         {"Esc", "solta a estrada: o próximo clique começa outra"}},
        {{"Clique no chão", "começa uma patrulha: ali nasce um soldado"},
         {"Mais cliques", "pontos por onde ele passa, em volta"},
         {"Arrastar ponto", "move"},
         {"Clique direito", "tira o ponto; com Shift, a patrulha e o soldado"},
         {"Esc", "solta a patrulha: o próximo clique começa outra"},
         {"Bolinha no soldado", "amarela desconfiado, vermelha alerta, laranja procurando"}},
        {{"Clique", "pinta o que está contornado de amarelo"},
         {"Lado da parede", "o lado inteiro, mesmo com portas e janelas no meio"},
         {"Só este bloco", "só o lado daquele bloco; serve para teto e piso"},
         {"Interior inteiro", "todas as paredes por dentro do prédio de uma vez"},
         {"Borracha", "tira a tinta"},
         {"Ctrl+Z", "desfaz"}},
        {{"Clique no chão", "põe um ponto; o muro se forma entre eles"},
         {"Clique no muro", "põe um ponto no meio (ou escolhe esse muro, se nenhum está escolhido)"},
         {"Arrastar ponto", "move"},
         {"Vão", "o botão da porta; depois cada clique num muro abre um (Esc termina)"},
         {"Clique direito", "tira o ponto ou o vão; com Shift, o muro inteiro"},
         {"Esc", "solta o muro: o próximo clique começa outro"},
         {"G", "liga e desliga a grade dos prédios"}},
        {{"Entradas", "cada clique no chão põe um ponto de onde o invasor pode começar"},
         {"Borda", "cada clique põe um ponto da linha em volta da base; sair dela com o cartão vence"},
         {"Arrastar ponto", "move"},
         {"Clique direito", "tira o ponto; na borda com Shift, a borda inteira"},
         {"Sem borda", "vale o de antes: se afastar o bastante"}}};
    return LINES[int(t)];
}

const std::vector<Line> CAMERA = {{"Botão direito", "segurar e mover: olha em volta"},
                                  {"W A S D", "anda"},
                                  {"Botão direito + Q / E", "desce e sobe"},
                                  {"Shift", "mais rápido"},
                                  {"Roda", "aproxima e afasta"}};
const std::vector<Line> GENERAL = {{"Tab", "joga e volta ao editor"},  {"1 a 8", "ferramentas"},
                                   {"Ctrl+Z / Ctrl+Y", "desfaz e refaz"}, {"G", "grade"}, {"L", "curvas de nível: altura do terreno"},
                                   {"Ctrl + clique", "num texto dos painéis: escrever outro no lugar"}, {"F1", "esconde os painéis"}};

void table(const char* id, const std::vector<Line>& lines) {
    if (!ImGui::BeginTable(id, 2, ImGuiTableFlags_SizingFixedFit)) return;
    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch);
    for (const Line& l : lines) {
        ImGui::TableNextColumn();
        ImGui::TextColored({1, 0.78f, 0.15f, 1}, "%s", words::say(l.keys).c_str());
        words::said(l.keys);
        ImGui::TableNextColumn();
        ImGui::TextWrapped("%s", words::say(l.does).c_str());
        words::said(l.does);
    }
    ImGui::EndTable();
}

void gap() {
    ImGui::SameLine(0, ImGui::GetStyle().ItemSpacing.x * 3);
}

void toggle(const char* icon, const char* tip, bool& on) {
    if (icon_button(icon, tip, on)) on = !on;
    ImGui::SameLine();
}

void grid_part(Editor& e) {
    if (icon_button(ICON_GRID, "Grade (G): peças e pontos se alinham, giro de 90°", e.grid)) e.grid = !e.grid;
    ImGui::SameLine(0, 2);
    if (icon_button(ICON_MORE "##grade", "Medidas da grade")) ImGui::OpenPopup("grade");
    if (ImGui::BeginPopup("grade")) {
        const float width = 110 * ImGui::GetStyle().FontScaleMain;
        ImGui::SetNextItemWidth(width);
        ImGui::DragFloat("Espaço", &e.grid_step, 0.05f, 0.25f, 8, "%.2f m");
        ImGui::SetNextItemWidth(width);
        ImGui::DragFloat("Altura do andar", &e.floor_step, 0.05f, 0.5f, 10, "%.2f m");
        ImGui::EndPopup();
    }
}

void tests_part(const World& w, std::vector<std::string>& commands) {  // the game's test tools (test_switch{})
    if (w.test_switches.empty()) return;
    const bool any = std::any_of(w.test_switches.begin(), w.test_switches.end(), [&](const TestSwitch& t) { return switch_is_on(w, t.name); });
    if (icon_button(ICON_TESTS, "Opções de teste", any)) ImGui::OpenPopup("testes");
    if (ImGui::BeginPopup("testes")) {
        for (const TestSwitch& t : w.test_switches) {
            bool on = switch_is_on(w, t.name);
            if (ui::checkbox(t.text + (t.key.empty() ? "" : " (" + t.key + ")") + "##" + t.name, &on)) commands.push_back("switch " + t.name);
        }
        ImGui::EndPopup();
    }
    ImGui::SameLine();
}

}  // namespace

void top_bar(Editor& e, const World& w, std::vector<std::string>& commands) {
    Editor::OpenPanels& open = e.open;
    const float s = ImGui::GetStyle().FontScaleMain;
    static float natural = 0;  // how wide the bar wants to be, at scale 1: in a window smaller than that the icons get closer
    const bool tight = natural * s > ImGui::GetMainViewport()->Size.x;
    const ImVec2 space = ImGui::GetStyle().ItemSpacing;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {(tight ? 3 : 7) * s, 6 * s});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {space.x * (tight ? 0.5f : 1), space.y});
    if (ImGui::BeginMainMenuBar()) {
        if (icon_button(ICON_PLAY, "Jogar (Tab)")) commands.push_back("play");
        gap();
        const int count = w.terrain.enabled ? 8 : 2;
        for (int i = 0; i < count; i++) {
            if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey(ImGuiKey_1 + i), false)) e.use_tool(Tool(i));
            if (i) ImGui::SameLine();
            const std::string tip = std::string(TOOL_NAMES[i]) + " (" + std::to_string(i + 1) + ")";
            if (icon_button(TOOL_ICONS[i], tip.c_str(), e.tool() == Tool(i))) e.use_tool(Tool(i));
        }
        gap();
        if (icon_button(ICON_UNDO, "Desfazer (Ctrl+Z)", false, e.edits.can_undo())) commands.push_back("undo");
        ImGui::SameLine();
        if (icon_button(ICON_REDO, "Refazer (Ctrl+Y)", false, e.edits.can_redo())) commands.push_back("redo");
        gap();
        grid_part(e);
        if (w.terrain.enabled) {
            ImGui::SameLine();
            if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_L, false)) e.contours = !e.contours;
            if (icon_button(ICON_LAYERS, "Curvas de nível (L): uma linha fina por metro, colorida a cada 5 m, grossa a cada 25 m.\nA cor diz a altura (legenda embaixo). Linhas juntas: subida forte.", e.contours)) e.contours = !e.contours;
        }
        gap();
        if (icon_button(ICON_FLAG, "Posição inicial: clique aqui e depois no chão.\nO jogo sempre começa nesse ponto.", e.player_pick))
            e.player_pick = !e.player_pick;
        if (w.map_folder != w.folder) {  // a game with maps
            ImGui::SameLine();
            if (icon_button(ICON_SAVE, "Versões do mapa: salvar como está e voltar quando quiser") || open.versions) ImGui::OpenPopup("versoes");
            open.versions = false;
            if (ImGui::BeginPopup("versoes")) versions_menu(w, commands), ImGui::EndPopup();
            ImGui::SameLine();
            if (icon_button(ICON_MAP, "Mapas e bases: abrir outro mapa; as bases deste mapa (nova, cópia, abrir)")) ImGui::OpenPopup("mapas");
            if (ImGui::BeginPopup("mapas")) maps_menu(e, w, commands), ImGui::EndPopup();
        }
        const float left = ImGui::GetCursorPosX();
        static float width = 0;  // the right side, as wide as it was in the last frame
        ImGui::SameLine(std::max(ImGui::GetCursorPosX() + 20 * s, ImGui::GetWindowWidth() - width - 8 * s));
        const float from = ImGui::GetCursorPosX();
        toggle(ICON_STEPS, "Próximos passos: o que já combinamos fazer", open.steps);
        toggle(ICON_NOTES, "Anotações: escreva aqui o que notar nos testes.\nSalva sozinho.", open.notes);
        toggle(ICON_IDEAS, "Ideias: o que ainda não foi decidido, para não esquecer.\nSó para você: não vai para o Claude.", open.ideas);
        toggle(ICON_OBJECTS, "Lista do que foi colocado", open.objects);
        toggle(ICON_TUNING, "Ajustes do jogo: velocidade, dano, câmera...", open.tuning);
        toggle(ICON_TIME, "Linha do tempo: rever os últimos segundos jogados", open.time);
        tests_part(w, commands);
        toggle(ICON_MODELS, "Aparência dos modelos", open.models);
        if (icon_button(ICON_SETTINGS, "Organizar os painéis")) ImGui::OpenPopup("paineis");
        if (ImGui::BeginPopup("paineis")) layout_menu(), ImGui::EndPopup();
        ImGui::SameLine();
        if (icon_button(ICON_HELP, "Ajuda da ferramenta em uso", open.help)) open.help = !open.help;
        ImGui::SameLine(0, 0);
        width = ImGui::GetCursorPosX() - from;
        if (!tight) natural = (left + width) / s + 28;
        ImGui::EndMainMenuBar();
    }
    ImGui::PopStyleVar(2);
}

// What each color of the height lines is: a strip at the bottom left (the shader's height_color, scene.frag).
void heights_legend() {
    static const struct {
        int meters;
        ImU32 color;
    } HEIGHTS[] = {{0, IM_COL32(77, 153, 255, 255)}, {25, IM_COL32(89, 217, 102, 255)}, {50, IM_COL32(255, 230, 64, 255)},
                   {75, IM_COL32(255, 140, 38, 255)}, {100, IM_COL32(255, 51, 38, 255)}, {150, IM_COL32(204, 89, 255, 255)}};
    const ImGuiDockNode* middle = ImGui::DockBuilderGetCentralNode(ImGui::GetID("editor_space"));
    const ImGuiViewport* view = ImGui::GetMainViewport();
    const ImVec2 corner = middle ? ImVec2{middle->Pos.x, middle->Pos.y + middle->Size.y} : ImVec2{view->Pos.x, view->Pos.y + view->Size.y};
    const float line = ImGui::GetTextLineHeight(), wide = line * 2.4f;
    const ImVec2 at{corner.x + line, corner.y - line * 2.6f};
    ImDrawList* list = ImGui::GetBackgroundDrawList(const_cast<ImGuiViewport*>(view));
    list->AddRectFilled({at.x - 8, at.y - 6}, {at.x + wide * 6 + 4, at.y + line * 1.6f + 4}, IM_COL32(15, 15, 15, 170), 5);
    for (int i = 0; i < 6; i++) {
        const float x = at.x + wide * float(i);
        if (i < 5) list->AddRectFilledMultiColor({x, at.y}, {x + wide, at.y + line * 0.4f}, HEIGHTS[i].color, HEIGHTS[i + 1].color, HEIGHTS[i + 1].color, HEIGHTS[i].color);
        list->AddText({x, at.y + line * 0.5f}, IM_COL32_WHITE, (std::to_string(HEIGHTS[i].meters) + (i == 5 ? " m" : "")).c_str());
    }
}

void help_window(Editor& e) {
    if (!e.open.help) return;
    const ImGuiViewport* view = ImGui::GetMainViewport();
    const float width = 400 * ImGui::GetStyle().FontScaleMain;
    ImGui::SetNextWindowPos({view->WorkPos.x + view->WorkSize.x * 0.76f - width - 24, view->WorkPos.y + 12}, ImGuiCond_Appearing);
    ImGui::SetNextWindowSize({width, 0}, ImGuiCond_Always);
    const Tool t = e.tool();
    const std::string title = std::string(TOOL_ICONS[int(t)]) + " " + words::say(TOOL_NAMES[int(t)]) + "###ajuda";
    if (ImGui::Begin(title.c_str(), &e.open.help, ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse)) {
        table("ferramenta", lines_of(t));
        if (ui::header("Câmera")) table("camera", CAMERA);
        if (ui::header("Atalhos gerais")) table("geral", GENERAL);
    }
    ImGui::End();
}

void message_now(const Editor& e) {
    static std::string shown;
    static double since = -10;
    if (e.message != shown) shown = e.message, since = ImGui::GetTime();
    const double age = ImGui::GetTime() - since;
    const std::string text = e.player_pick ? "Clique no chão para marcar a posição inicial" : shown;
    if (text.empty() || (age > 3 && !e.player_pick)) return;
    const ImGuiViewport* view = ImGui::GetMainViewport();
    const ImVec2 size = ImGui::CalcTextSize(text.c_str());
    const ImVec2 at{view->Pos.x + (view->Size.x - size.x) / 2, view->Pos.y + view->Size.y * 0.88f};
    const float fade = e.player_pick ? 1.0f : float(std::clamp(3 - age, 0.0, 1.0));
    ImDrawList* list = ImGui::GetBackgroundDrawList(const_cast<ImGuiViewport*>(view));
    list->AddRectFilled({at.x - 12, at.y - 7}, {at.x + size.x + 12, at.y + size.y + 7}, IM_COL32(15, 15, 15, int(190 * fade)), 6);
    list->AddText(at, IM_COL32(255, 255, 255, int(255 * fade)), text.c_str());
}
