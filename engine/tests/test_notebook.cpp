// The owner's panels: next steps and his answers; notes typed, saved, copied, with a picture pasted, through the real
// panels (no window).
#include "editor_ui.h"
#include "imgui.h"
#include "support.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace {

namespace fs = std::filesystem;
std::string clipboard;

std::string content(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}

struct Screen {  // one panel alone, 400 x 300
    std::string folder = (fs::temp_directory_path() / "clai_notebook").generic_string();
    Notebook n;
    Thumbnails thumbs{""};
    bool steps, ideas = false;
    explicit Screen(bool steps) : steps(steps) {
        fs::remove_all(folder), fs::create_directories(folder);
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = {400, 300}, io.IniFilename = nullptr, io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        ImGui::GetPlatformIO().Platform_SetClipboardTextFn = [](ImGuiContext*, const char* t) { clipboard = t; };
        ImGui::GetPlatformIO().Platform_GetClipboardTextFn = [](ImGuiContext*) { return ""; };
        n.open(folder);
    }
    ~Screen() { ImGui::DestroyContext(), fs::remove_all(folder); }
    void frames(int count) {
        for (int i = 0; i < count; i++) {
            ImGui::GetIO().DeltaTime = 1.0f / 60;
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({0, 0}), ImGui::SetNextWindowSize({400, 300});
            ImGui::Begin("painel", nullptr, ImGuiWindowFlags_NoTitleBar);
            if (ideas) ideas_panel(n, thumbs);
            else if (steps) steps_panel(n, thumbs);
            else notes_panel(n, thumbs);
            ImGui::End(), ImGui::Render();
        }
    }
    void click(float x, float y) {
        ImGui::GetIO().AddMousePosEvent(x, y);
        for (const bool down : {true, false}) frames(1), ImGui::GetIO().AddMouseButtonEvent(0, down), frames(1);
        frames(1);
    }
    void type(const std::string& text) { ImGui::GetIO().AddInputCharactersUTF8(text.c_str()), frames(3); }
    void paste() {
        ImGuiIO& io = ImGui::GetIO();
        io.AddKeyEvent(ImGuiMod_Ctrl, true), io.AddKeyEvent(ImGuiKey_V, true), frames(3);
        io.AddKeyEvent(ImGuiKey_V, false), io.AddKeyEvent(ImGuiMod_Ctrl, false), frames(3);
    }
};

}  // namespace

void tests_notebook() {
    test("proximos passos: secoes, tipos e detalhes; respostas vao e voltam", [] {
        const auto s = read_steps("solta\n# Agora\r\n> Base em arquivo\n  linha um\n  linha dois\n\nx Feito\n? Nome final\n- Depois\n-sem espaco\n* Testar\n");
        check(s.size() == 6 && s[0].kind == Step::section && s[0].text == "Agora" && s[1].kind == Step::now, "tipos");
        check(s[1].detail == "linha um\nlinha dois" && s[2].kind == Step::done && s[3].kind == Step::question, "detalhes");
        check(s[4].kind == Step::todo && s[4].detail == "-sem espaco" && s[5].kind == Step::test, "a fazer e testar");
        const auto g = read_steps("## Primeiro gameflow\n# Proximos\n- Recursos\n## Geracao de terreno\n# Proximos\n> Visual\n");
        check(g.size() == 6 && g[0].kind == Step::group && g[0].text == "Primeiro gameflow" && g[1].kind == Step::section && g[3].kind == Step::group, "grupos");
        const std::map<std::string, Answer> said{{"Curvas", {true, ""}}, {"Estrada", {false, "# torta\n\nok"}}, {"Nada", {}}};
        const auto back = read_answers(write_answers(said));
        check(back.size() == 2 && back.at("Curvas").worked && !back.at("Estrada").worked && back.at("Estrada").note == "# torta\n\nok", write_answers(said));
        check(images_in("a [imagem 3] b [imagem 12] [imagem 3] [imagem x] [imagem ") == std::vector<int>{3, 12}, "imagens");
    });
    test("anotacoes: digitar salva na hora; colar imagem; copiar tudo; mudanca de fora aparece", [] {
        Screen s(false);
        const std::string file = s.folder + "/notes.txt";
        s.n.clipboard = [] { return Image{2, 1, {255, 0, 0, 0, 0, 255, 0, 0}}; };
        s.frames(3);
        std::string typed;
        for (int i = 0; i < 40; i++) typed += "câmera ruim ";  // longer than any first buffer
        s.type(typed), s.paste(), s.type(" aqui");
        typed += "[imagem 1] aqui";
        check(content(file) == typed, "salvo: " + content(file).substr(typed.size() - 40));
        const Image kept = read_png(s.n.image_path(1));
        check(kept.width == 2 && kept.rgba[0] == 255 && kept.rgba[3] == 255, "imagem guardada, sem transparencia");
        s.click(30, 18);  // Copiar tudo
        check(clipboard.rfind(typed, 0) == 0 && clipboard.find("1: " + s.n.image_path(1)) != std::string::npos, "copiado: " + clipboard);
        std::ofstream(file, std::ios::binary) << "de fora";
        fs::last_write_time(file, fs::last_write_time(file) + std::chrono::seconds(5));
        ImGui::GetIO().AddMousePosEvent(-1, -1);
        s.frames(3);
        check(s.n.notes.text == "de fora" && content(file) == "de fora", "de fora: " + s.n.notes.text);
    });
    test("ideias: digitar salva em ideas.txt; nunca vao para o Claude nem no Copiar tudo", [] {
        Screen s(false);
        s.ideas = true;
        s.frames(3);
        s.type("roubar estoque");
        check(content(s.folder + "/ideas.txt") == "roubar estoque", "salvo: " + content(s.folder + "/ideas.txt"));
        check(s.n.empty() && s.n.everything().find("roubar") == std::string::npos, "fora do envio: " + s.n.everything());
    });
    test("proximos passos: 'Deu certo' e nota em cada um; enviar ao Claude deixa tudo num arquivo", [] {
        Screen s(true);
        std::ofstream(s.folder + "/next_steps.txt") << "* Curvas de nivel\n* Estrada\n";
        s.frames(3);
        check(s.n.steps.size() == 2 && !s.n.listening() && !s.n.sent(), "passos lidos");
        for (float y = 40; y < 90 && !s.n.answers["Curvas de nivel"].worked; y += 5) s.click(45, y);  // down the first step until its button
        check(s.n.answers["Curvas de nivel"].worked, "Deu certo: " + content(s.folder + "/answers.txt"));
        s.n.answers["Estrada"].note = "torta", s.n.save_answers();
        s.click(30, 18);  // Enviar ao Claude
        const std::string sent = content(s.folder + "/send.txt");
        check(s.n.sent() && sent.find("- Curvas de nivel: deu certo") != std::string::npos && sent.find("- Estrada\n  torta") != std::string::npos, "enviado: " + sent);
        std::ofstream(s.folder + "/listening") << "";
        check(s.n.listening(), "ouvindo");
        Notebook again;
        again.open(s.folder), again.refresh();
        check(again.answers["Curvas de nivel"].worked && again.answers["Estrada"].note == "torta", "reaberto");
    });
}
