#include "editor_panel.h"
#include "editor_ui_layout.h"
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlgpu3.h"
#include "editor_ui_words.h"
#include <SDL3/SDL.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace {

class ImGuiLayer : public FrameLayer {
public:
    ImGuiLayer(Video& video, std::function<void()> ui) : ui(std::move(ui)) {
        auto* window = static_cast<SDL_Window*>(video.native_window());
        auto* device = static_cast<SDL_GPUDevice*>(video.native_device());
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        // Panels dock to the edges or go loose, even out of the window (another monitor). Where they are is saved
        // on this computer (not next to the game, not in git): each person keeps their own.
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_ViewportsEnable;
        ini = std::string(editor_settings_folder()) + "paineis-3.ini";  // a new number when the old places do not fit
        if (std::ifstream mine(ini), old(std::string(editor_settings_folder()) + "paineis-2.ini"); !mine && old) {
            std::stringstream s;
            s << old.rdbuf();
            std::ofstream(ini) << panels_by_id(s.str());
        }
        io.IniFilename = ini.c_str();
        // Text with accents (Atkinson Hyperlegible) and the icons (Lucide) merged into it.
        if (std::filesystem::exists(CLAI_FONT)) {
            io.Fonts->AddFontFromFileTTF(CLAI_FONT, 15);
            ImFontConfig icons;
            icons.MergeMode = true, icons.GlyphOffset.y = 2, icons.GlyphMinAdvanceX = 15;
            if (std::filesystem::exists(CLAI_ICON_FONT)) io.Fonts->AddFontFromFileTTF(CLAI_ICON_FONT, 15, &icons);
        }
        ImGui_ImplSDL3_InitForSDLGPU(window);
        ImGui_ImplSDLGPU3_InitInfo info;
        info.Device = device;
        info.ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(device, window);
        ImGui_ImplSDLGPU3_Init(&info);
    }
    ~ImGuiLayer() override {
        ImGui_ImplSDLGPU3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
    }
    void event(const void* e) override {
        const auto* event = static_cast<const SDL_Event*>(e);
        if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.button == SDL_BUTTON_LEFT && (SDL_GetModState() & SDL_KMOD_CTRL) && words::click()) return;
        ImGui_ImplSDL3_ProcessEvent(event);
    }
    bool wants_mouse() const override { return ImGui::GetIO().WantCaptureMouse; }
    bool wants_keyboard() const override { return ImGui::GetIO().WantTextInput; }
    void drop_keyboard() override { drop = true; }
    void draw(void* command_buffer, void* target) override {
        auto* cmd = static_cast<SDL_GPUCommandBuffer*>(command_buffer);
        ImGui_ImplSDLGPU3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        layout_before_frame();
        ImGui::NewFrame();
        if (drop) ImGui::SetWindowFocus(nullptr), drop = false;  // leaves the field (keeps what was typed)
        ui();
        ImGui::Render();
        ImDrawData* data = ImGui::GetDrawData();
        ImGui_ImplSDLGPU3_PrepareDrawData(data, cmd);
        SDL_GPUColorTargetInfo color{};
        color.texture = static_cast<SDL_GPUTexture*>(target);
        color.load_op = SDL_GPU_LOADOP_LOAD, color.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color, 1, nullptr);
        ImGui_ImplSDLGPU3_RenderDrawData(data, cmd, pass);
        SDL_EndGPURenderPass(pass);
        if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)  // panels out of the window
            ImGui::UpdatePlatformWindows(), ImGui::RenderPlatformWindowsDefault();
    }

private:
    std::function<void()> ui;
    std::string ini;
    bool drop = false;
};

}  // namespace

std::unique_ptr<FrameLayer> make_editor_layer(Video& video, std::function<void()> ui) {
    return std::make_unique<ImGuiLayer>(video, std::move(ui));
}

Image copied_image() {
    if (SDL_HasClipboardText()) return {};
    for (const char* kind : {"image/png", "image/bmp"}) {
        size_t size = 0;
        void* data = SDL_GetClipboardData(kind, &size);
        const Image img = data && size ? read_image(data, size) : Image{};
        SDL_free(data);
        if (!img.rgba.empty()) return img;
    }
    return {};
}

const char* editor_settings_folder() {
    static std::string folder;
    if (folder.empty()) {
        char* p = SDL_GetPrefPath("CLAIEngine", "editor");
        folder = p ? p : "./";
        SDL_free(p);
        for (char& c : folder)
            if (c == '\\') c = '/';
    }
    return folder.c_str();
}
