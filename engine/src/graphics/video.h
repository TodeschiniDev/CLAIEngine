#pragma once
#include "image.h"
#include "meshes.h"
#include "matrix.h"
#include "text.h"
#include <array>
#include <memory>
#include <string>
#include <vector>

// One object to draw: which mesh, where (matrix), what color.
struct DrawItem {
    int mesh = 0;
    Mat4 model;
    float color[3] = {1, 1, 1};
    int object = -1;  // which object of the world it draws (-1: none): the editor shows one being dragged
    bool contours = false;  // lines every meter of height, stronger every 5 (the editor)
    bool cut = false;  // opens where it hides the character (View::cut)
    bool ghost = false;  // of the followed character: as see-through as View::solid says
    bool shadow = true;  // false: light itself (a shot's streak), no shadow
    float glow = 0;  // 0 = only reflects light; 1 = shines by itself (lamp, torch); above 1: that much brighter (glows around)
    bool grain = false;  // concrete made by the shader (stains, streaks, speck): the blocks, which have no texture
    bool glass = false;  // a pane: drawn after the rest, see-through and smooth (video_internal.h); no shadow
    bool ground = false;  // the terrain, roads, sea: the rain falls on it (not in the rain's map, shadow_gpu.cpp)
};

// An animated character to draw: its skinned mesh and texture, where, and its bones in this frame
// (skin matrices from the Animator: mesh space -> posed mesh space, columns).
struct SkinnedItem {
    int mesh = 0, texture = -1;  // from upload_skinned / upload_texture (-1 = white)
    int normal_map = -1, rough_map = -1;  // its relief and shine maps, as a Mesh's (-1 = none)
    Mat4 model;
    std::vector<std::array<float, 16>> bones;
    float tint[3] = {1, 1, 1};
    bool ghost = false;  // as DrawItem
};

// Scene light for a frame (world positions). Default: bright day, no fog.
struct Lighting {
    float sky[3] = {0.55f, 0.7f, 0.85f};
    float ambient_light = 0.35f, sun = 0.65f;
    float fog[3] = {0.55f, 0.7f, 0.85f};
    float fog_start = 0, fog_end = 0;  // fim <= inicio: sem nevoa
    float ground[3] = {0.5f, 0.45f, 0.375f};  // color of the ground around (the light from below takes its tint)
    struct Point {
        float pos[3], range, color[3], intensity;
        float edge = 0;  // 0 = fades gradually; e.g. 0.2 = full until the last 20% of range
    };
    Point points[8];
    int point_count = 0;
    bool has_beacon = false;
    bool beacon_is_lamp = false;  // what it lights comes from lamps (with shadows); here only its beam and its lantern
    float beacon_pos[3] = {0, 0, 0}, beacon_dir[3] = {1, 0, 0}, beacon_cos = 0.9f, beacon_range = 30;
    float beacon_color[3] = {1, 1, 1}, beacon_intensity = 0, beacon_air = 0;  // air: how much the beam itself is seen in the haze
    float sun_way[3] = {0.37139068f, 0.74278135f, 0.55708601f}, sun_color[3] = {1, 1, 1};  // toward the sun (or the moon), length 1
    // Lamps (lamp{}): a cone of light with its own shadows.
    static constexpr int MOST_LAMPS = 12;
    struct Lamp {
        float at[3], way[3], color[3];  // color: times the intensity
        float range = 10, angle = 1, skip = 0.3f;  // angle: radians each side; skip: nothing nearer makes a shadow
    };
    std::vector<Lamp> lamps;  // at most MOST_LAMPS
    // After the scene: how bright all of it (1 = as lit), the glow around what passes 'bloom_threshold' (0 = none),
    // bright parts bent under white instead of clipping. tone false: straight to the screen, as before 18/12/2026.
    bool tone = true;
    float exposure = 1, bloom = 0.35f, bloom_threshold = 1;
    float shadow_soft = 2;  // sun shadows: edge width, about 8 cm each (0 = hard)
    float ao = 0.6f, ao_size = 1;
    float smooth = 0;         // jagged edges smoothed after it all (0 = no, 1 = yes)
    float picture_scale = 1;  // the scene drawn this much larger, then brought down (1 to 2: finer edges, costs its square)
    float far_hills = 0;
    float clouds = 0;
    float saturation = 1;  // color strength after it all (1 = as is, 0 = gray)
    float shafts = 0;      // light of a low sun through the haze, around what stands against it (0 = none)  // how much of the sky they cover (0 to 1)
    float wet = 0;  // wet ground and puddles (0 dry, 1 after heavy rain); the puddles mirror what is around (post)  // mountains painted on the sky beyond the map (1 = usual height; 0 = none)  // shade in corners and creases (screen space, after the scene; 0 = none); its reach in meters
};

// What the last frame drew (for the on-screen measurements).
struct FrameStats {
    unsigned drawn = 0, culled = 0, batches = 0;  // objects drawn, objects outside the view, draw calls
};

// Drawing over the scene (text, bars, pictures), in pixels from the top-left corner.
// A corner of a see-through triangle in the world: meters, color with transparency (a).
struct VeilVertex {
    float pos[3] = {0, 0, 0}, color[4] = {1, 1, 1, 0.3f};
};

struct Overlay {
    struct Text {
        float x = 0, y = 0, size = 20, color[4] = {1, 1, 1, 1};
        std::string text;  // UTF-8
    };
    struct Rect {
        float x = 0, y = 0, l = 0, a = 0, color[4] = {1, 1, 1, 1};
    };
    std::vector<Rect> rects;  // desenhados antes dos textos
    void add(const Overlay& o);  // o on top of this one
    std::vector<Text> texts;
    struct Picture {
        float x = 0, y = 0, l = 0, a = 0, color[4] = {1, 1, 1, 1};
        std::string file;  // in the folder given to Video::pictures_from
    };
    std::vector<Picture> pictures;  // drawn after the rects, before the texts
    std::vector<VeilVertex> veil;  // see-through triangles in the world, 3 vertices each (gizmos, throw arc)
    bool empty() const { return rects.empty() && texts.empty() && pictures.empty(); }
};inline void Overlay::add(const Overlay& o) {
    rects.insert(rects.end(), o.rects.begin(), o.rects.end()), texts.insert(texts.end(), o.texts.begin(), o.texts.end());
}


// Um jogador: direcoes seguradas e pulo apertado neste quadro.
struct PlayerInput {
    bool forward = false, backward = false, left = false, right = false;
    bool jump = false;
    bool action = false;  // take, drop, use (one step, like the jump)
    bool crouch = false, attack = false;  // pressed this frame: C / B (circle); left click / RB
    bool reload = false;  // pressed: R / X (square), when the level has controls{ aim = true }
    bool cover = false;   // pressed: Q / Y (north): "cover"
    bool toss = false;    // held: G / LB: shows the throw ("toss" each step); let go: "throw"
    bool thrown = false;  // set by PlayerKeys when the toss is let go (not cancelled)
    float lift = 0;       // while tossing: mouse wheel / d-pad up and down, the arc higher (+) or lower (-)
    bool aim = false, fire = false;  // held: right and left mouse button / LT and RT
    bool run = false;     // held (Left Shift): the keys at full speed (else the level's controls{ walk })
    float stick[2] = {0, 0};  // analog stick (side, forward), length 0 to 1; 0 = use the directions above
    // A press this frame: its command goes to one step only, not every step of the frame (app.cpp).
    bool pressed() const { return jump || action || crouch || attack || reload || thrown || cover; }
};

// Teclado, mouse e controle desde o ultimo quadro.
// Jogador 1: WASD + Espaco, F age, Shift esquerdo corre, C agacha, clique ataca. Jogador 2: controle (alavanca esquerda + A,
// X/quadrado age, B/bola agacha, RB ataca) ou setas + Enter, Shift direito age.
struct Controls {
    PlayerInput player[2];
    bool gamepad_connected = false;
    bool close = false;
    bool turn_left = false, turn_right = false;                // Q, E (seguradas)
    float pad_left[2] = {0, 0}, pad_right[2] = {0, 0};          // the pad's sticks as they are: x, y (down > 0), -1 to 1
    float turn = 0, look = 0;                                  // right stick past its dead zone (read_sticks): right, down
    std::string notice;                                        // ex.: controle conectado (para o dono ver)
    bool toggle_pause = false, restart = false, photo = false;     // P/Esc/Start, R, F12 (apertadas)
    bool menu_up = false, menu_down = false, confirm = false;  // setas/W/S/direcional; Enter/Espaco/A
    float wheel = 0;                                           // roda do mouse
    float mouse_dx = 0, mouse_dy = 0;                          // mouse movement (pixels) while captured
    bool stats = false;                                        // F3 (pressed): on-screen measurements
    int test_key = 0;                                          // F5..F8 (pressed): 5..8, the game's test switches
    // Mouse in window pixels and the editor's keys (Tab, Ctrl+Z, Ctrl+Y, Delete, Q/E pressed).
    float mouse_x = 0, mouse_y = 0;
    bool mouse_left = false, mouse_left_down = false, mouse_left_up = false, mouse_right = false;
    bool mouse_away = false;  // over a panel or outside the window: no hover or preview under it
    bool fast = false;  // Shift (held): the editor's camera goes faster
    bool free = false;  // Alt (held): the editor puts points exactly under the mouse (no snapping)
    bool ctrl = false;  // Ctrl (held): Ctrl+click on a character or a patrol point opens its window (the editor)
    bool duplicate = false, select_all = false, bring = false;  // Ctrl+D, Ctrl+A, M (the editor)
    bool edit_toggle = false, undo = false, redo = false, erase = false, rotate_left = false, rotate_right = false;
    bool grid_toggle = false, raise = false, lower = false, settle = false;  // G, Page Up, Page Down, B or End (the editor)
    bool restart_dev = false;  // F9: start the match again (making the game only: creation.h)
};

// Drawn last over each frame by its own code (the editor's panels), with the SDL objects passed as void*:
// only the layer's file sees its library. It also sees every window event first, and can keep the mouse
// or the keyboard from the game (while the pointer is over a panel, or a field is being typed in).
class FrameLayer {
public:
    virtual ~FrameLayer() = default;
    virtual void event(const void* sdl_event) = 0;
    virtual bool wants_mouse() const = 0;
    virtual bool wants_keyboard() const = 0;
    virtual void drop_keyboard() {}  // a click on the world: the field being typed in lets go of the keys
    virtual void draw(void* command_buffer, void* target) = 0;
};

// Only door to SDL3/SDL_GPU (only video.cpp, the *_gpu.cpp files, video_internal.h and input.cpp include SDL).
// Modo teste: placa simulada (lavapipe), sem janela. Modo janela: placa de verdade.
class Video {
public:
    enum class Mode { test, window };
    explicit Video(Mode mode);
    ~Video();
    Video(const Video&) = delete;
    Video& operator=(const Video&) = delete;

    std::string gpu_name() const;
    void load_shaders(const std::string& vert_spv, const std::string& frag_spv);
    int upload(const Mesh& m);  // devolve o numero da malha
    void release_mesh(int mesh);  // frees a mesh (the number may be reused by the next upload)
    FrameStats stats() const;
    // Overlay shaders (overlay.vert/frag) and the font: without them the overlay is not drawn.
    void load_overlay(const std::string& vert_spv, const std::string& frag_spv, const std::string& font_ttf);
    void load_veil(const std::string& vert_spv, const std::string& frag_spv);  // Overlay::veil
    // Overlay::Picture: its shader, and the folder its files are read from (each once, when first drawn).
    void load_pictures(const std::string& frag_spv, const std::string& folder);
    const Font& font() const;
    // Animated characters (skinned.vert/frag): without these shaders, SkinnedItems are not drawn.
    void load_skinned_shaders(const std::string& vert_spv, const std::string& frag_spv);
    int upload_skinned(const std::vector<SkinnedVertex>& vertices, const std::vector<uint32_t>& indices);
    int upload_texture(const Image& img);  // RGBA, with mipmaps; returns the texture number

    Image photo(int width, int height, const View& v, const std::vector<DrawItem>& scene,
                const Lighting& light = Lighting{}, const Overlay& overlay = Overlay{},
                const std::vector<SkinnedItem>& skinned = {});
    // background: never takes the keyboard or comes in front (a test of Claude's beside the owner's work).
    void open_window(int width, int height, const std::string& title, bool background = false);
    void window_size(int& width, int& height) const;
    void capture_mouse(bool on);  // mouse hidden and moving the camera (third person)  // em pixels
    void frame(const View& v, const std::vector<DrawItem>& scene, const Lighting& light = Lighting{},
                const Overlay& overlay = Overlay{}, const std::vector<SkinnedItem>& skinned = {});
    Controls controls();
    void set_layer(FrameLayer* layer);  // nullptr = none
    void* native_window() const;        // SDL_Window*, for the layer
    void* native_device() const;        // SDL_GPUDevice*
    void* native_texture(int texture) const;  // SDL_GPUTexture* of upload_texture's number (nullptr: none)

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};
