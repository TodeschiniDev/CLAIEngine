// The editor's texts changed in place: Ctrl+click on one, write another; through the real panels (no window).
#include "editor_ui.h"
#include "editor_ui_layout.h"
#include "imgui.h"
#include "support.h"
#include "editor_ui_words.h"
#include <filesystem>
#include <fstream>
#include <iterator>

namespace {

namespace fs = std::filesystem;

struct Words {
    std::string file = (fs::temp_directory_path() / "clai_words" / "texts.txt").generic_string();
    bool pressed = false;
    ImVec2 at_button, at_icon;
    Words() {
        fs::remove_all(fs::path(file).parent_path()), fs::create_directories(fs::path(file).parent_path());
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = {900, 600}, io.IniFilename = nullptr, io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        words::open(file);
    }
    ~Words() { words::open(""), ImGui::DestroyContext(), fs::remove_all(fs::path(file).parent_path()); }
    void frames(int count) {
        for (int i = 0; i < count; i++) {
            ImGui::GetIO().DeltaTime = 1.0f / 60;
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({0, 0}), ImGui::SetNextWindowSize({400, 300});
            ui::begin("Peças", "###Peças");
            pressed = ui::button("Juntar") || pressed;
            at_button = middle();
            icon_button("X", "Ir até lá (F)\nde verdade");
            at_icon = middle();
            ImGui::End();
            words::frame();
            ImGui::Render();
        }
    }
    static ImVec2 middle() { return {(ImGui::GetItemRectMin().x + ImGui::GetItemRectMax().x) / 2, (ImGui::GetItemRectMin().y + ImGui::GetItemRectMax().y) / 2}; }
    void over(ImVec2 p) { ImGui::GetIO().AddMousePosEvent(p.x, p.y), frames(3); }
    void write(const char* text) {
        ImGuiIO& io = ImGui::GetIO();
        io.AddKeyEvent(ImGuiMod_Ctrl, true), io.AddKeyEvent(ImGuiKey_A, true), frames(2);
        io.AddKeyEvent(ImGuiKey_A, false), io.AddKeyEvent(ImGuiMod_Ctrl, false), frames(1);
        io.AddInputCharactersUTF8(text), frames(3);
        io.AddKeyEvent(ImGuiKey_Enter, true), frames(2), io.AddKeyEvent(ImGuiKey_Enter, false), frames(2);
    }
    std::string saved() {
        std::ifstream in(file, std::ios::binary);
        return {std::istreambuf_iterator<char>(in), {}};
    }
};

}  // namespace

void tests_words() {
    test("textos do editor: Ctrl+clique num botao abre a caixa, o novo aparece e fica guardado; fora de um texto, nada", [] {
        Words p;
        p.frames(3), p.over({300, 250});
        check(!words::click(), "lugar vazio");
        p.over(p.at_button);
        check(words::click(), "em cima do botao");
        p.frames(3), p.write("Unir peças");
        check(contains(p.saved(), "= Juntar\n> Unir peças\n"), "guardado: " + p.saved());
        check(!p.pressed && words::say("Juntar") == "Unir peças" && words::say("\xee\x85\x88 Juntar##x") == "\xee\x85\x88 Unir peças##x", "com icone e identidade");
        check(words::label("Juntar") == "Unir peças###Juntar", "identidade: " + words::label("Juntar"));
        p.over(p.at_button);
        for (const bool down : {true, false}) ImGui::GetIO().AddMouseButtonEvent(0, down), p.frames(2);
        check(p.pressed, "o botao continua funcionando");
    });
    test("textos do editor: dica com duas linhas, voltar ao original, arquivo mudado de fora; o painel guarda o lugar", [] {
        Words p;
        p.frames(3), p.over(p.at_icon);
        check(words::click(), "a dica de um icone");
        words::change("Ir até lá (F)\nde verdade", "Olhar (F)\nde perto");
        check(contains(p.saved(), "= Ir até lá (F)\\nde verdade\n> Olhar (F)\\nde perto\n"), p.saved());
        words::open(p.file);
        check(words::say("Ir até lá (F)\nde verdade") == "Olhar (F)\nde perto", "lido de volta");
        words::change("Ir até lá (F)\nde verdade", "");
        check(words::say("Ir até lá (F)\nde verdade") == "Ir até lá (F)\nde verdade" && !contains(p.saved(), "\n="), "original: " + p.saved());
        check(panels_by_id("[Window][Peças]\nPos=1\n[Window][Objetos]\n[Window][###Propriedades]\n") == "[Window][###Peças]\nPos=1\n[Window][###Objetos]\n[Window][###Propriedades]\n", "lugares de antes");
    });
}
