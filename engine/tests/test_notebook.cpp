// The owner's panels: next steps read from text; notes typed, saved and copied through the real panel (no window).
#include "editor_ui.h"
#include "imgui.h"
#include "support.h"
#include <filesystem>
#include <fstream>
#include <iterator>

namespace {

std::string clipboard;

std::string content(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}

void frame(Notebook& n) {
    ImGui::GetIO().DeltaTime = 1.0f / 60;
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({0, 0}), ImGui::SetNextWindowSize({400, 300});
    ImGui::Begin("notas", nullptr, ImGuiWindowFlags_NoTitleBar), notes_panel(n), ImGui::End();
    ImGui::Render();
}

}  // namespace

void tests_notebook() {
    test("proximos passos: secoes, tipos e detalhes", [] {
        const auto s = read_steps("solta\n# Agora\r\n> Base em arquivo\n  linha um\n  linha dois\n\nx Feito\n? Nome final\n- Depois\n-sem espaco\n");
        check(s.size() == 5 && s[0].kind == Step::section && s[0].text == "Agora" && s[1].kind == Step::now, "tipos");
        check(s[1].detail == "linha um\nlinha dois" && s[2].kind == Step::done && s[3].kind == Step::question, "detalhes");
        check(s[4].kind == Step::todo && s[4].detail == "-sem espaco", "a fazer");
    });
    test("anotacoes: digitar salva na hora; copiar tudo; mudanca de fora aparece", [] {
        const std::string folder = (std::filesystem::temp_directory_path() / "clai_notebook").string(), file = folder + "/notes.txt";
        std::filesystem::remove_all(folder);
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = {400, 300}, io.IniFilename = nullptr, io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        ImGui::GetPlatformIO().Platform_SetClipboardTextFn = [](ImGuiContext*, const char* t) { clipboard = t; };
        Notebook n;
        n.folder = folder;
        for (int i = 0; i < 3; i++) frame(n);
        std::string typed;
        for (int i = 0; i < 40; i++) typed += "câmera ruim ";  // longer than any first buffer
        io.AddInputCharactersUTF8(typed.c_str());
        for (int i = 0; i < 3; i++) frame(n);
        check(content(file) == typed, "salvo: " + content(file).substr(0, 60));
        io.AddMousePosEvent(30, 18);  // Copiar tudo
        for (const bool down : {true, false}) frame(n), io.AddMouseButtonEvent(0, down), frame(n);
        frame(n);
        check(clipboard == typed, "copiado: " + clipboard.substr(0, 60));
        std::ofstream(file, std::ios::binary) << "de fora";
        std::filesystem::last_write_time(file, std::filesystem::last_write_time(file) + std::chrono::seconds(5));
        io.AddMousePosEvent(-1, -1);
        for (int i = 0; i < 3; i++) frame(n);
        check(n.notes == "de fora" && content(file) == "de fora", "de fora: " + n.notes);
        Notebook again;
        again.folder = folder, again.refresh();
        check(again.notes == "de fora" && again.error.empty(), "reaberto");
        ImGui::DestroyContext();
        std::filesystem::remove_all(folder);
    });
}
