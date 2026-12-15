// Apresentacao definida na fase: luzes, ceu, paineis, sons, textos. Nao muda a partida (fica fora do estado).
#pragma once
#include "physics.h"
#include <array>
#include <map>
#include <string>
#include <vector>

// Luz pontual: presa a um objeto (segue ele) ou parada em x, y, z.
struct Light {
    std::string object;
    Vector3 pos;
    float color[3] = {1, 0.85f, 0.6f};
    double range = 5, intensity = 1;
    double edge = 0;  // 0 = esmaece aos poucos; ex. 0.2 = forte ate os ultimos 20% do alcance (disco nitido)
    // Opcional: nome de um valor do objeto (ex.: "oleo"). Abaixo de 'reserva' a luz enfraquece; em 0, apaga.
    std::string fuel;
    double low_fuel = 20;
};
// Enfeite: peca so de desenho (sem fisica), presa a um objeto. Ex.: a lanterna na mao do faroleiro.
struct Attachment {
    std::string object;
    ShapeKind shape = ShapeKind::box;
    double size = 0.1;  // metade da aresta ou raio
    Vector3 offset;          // posicao em relacao ao centro do objeto (nao gira com ele)
    float color[3] = {1, 1, 1};
    double glow = 0;     // 1 = brilha sozinho
};
// Farol: feixe que gira em volta do eixo vertical. Angulo vem do passo (igual em todas as maquinas).
struct Beacon {
    bool exists = false;
    std::string object;
    Vector3 pos;
    float color[3] = {1, 0.9f, 0.6f};
    double range = 30, intensity = 3, aperture = 0.35, yaw = 0.8, tilt = -0.12;  // radianos, rad/s
    std::string fuel;  // como na Luz
    double low_fuel = 20;
};
// Painel na tela: rotulo e barra de um valor de um objeto (ex.: o oleo da lampada). Posicao em fracao da tela.
struct Panel {
    std::string object, value, label;
    double max_value = 100, x = 0.03, y = 0.04, width = 0.22;
    float color[3] = {1, 0.8f, 0.4f};
    bool text = false;  // the value is a text, written after the label (no bar)
};
// icon { object = "player", value = "seen", images = { "hud/eye_0.png", "hud/eye_1.png", "hud/eye_2.png" },
//        colors = { {1, 1, 1}, ... }, x = 0.03, y = 0.82, size = 0.08 }: a picture on the screen chosen by the value
// (0 to 1 in equal parts: the first image for the lowest); none while the value is missing. size: of the screen's
// height; x, y: its top left corner, parts of the screen. Images from the game's assets folder.
struct Icon {
    std::string object, value;
    std::vector<std::string> images;
    std::vector<std::array<float, 3>> colors;  // one per image (missing: white)
    double x = 0.03, y = 0.8, size = 0.08;
};
// crosshair { object = "player", value = "aiming", spread = "spread", hit = "hit" }: four small bars in the middle of
// the screen while 'value' is not 0. spread: degrees between bars and center; hit: 1 = orange, 2 = red (it fell).
struct Crosshair {
    std::string object, value, spread, hit;
};
// hurt { object = "player", value = "hurt", x = "hurt_x", z = "hurt_z" }: red edges as strong as 'value' (0 to 1) and a
// mark around the middle of the screen on the side of the point x, z (where the shot came from).
struct Hurt {
    std::string object, value, x, z;
};
// game.trace(x1, y1, z1, x2, y2, z2, seconds, thickness, r, g, b, holder): a glowing line (a ball when both ends are the
// same). holder: the object whose held item, as drawn, the line leaves from (its tip); without one, from x1, y1, z1.
struct Trace {
    Vector3 from, to;
    uint64_t born = 0, until = 0;  // steps
    float size = 0.01f, color[3] = {1, 1, 1};
    std::string holder;
    float light = 0;  // m: also lights what is around it, that far (the flash of a shot)
};
// game.mark(x, y, z, dx, dy, dz): a bullet hole on the still thing met there (marks.cpp draws it, with a few sparks).
struct Mark {
    Vector3 at;
    float normal[3] = {0, 1, 0};
    std::string object, archetype;  // gone when the piece goes or becomes another (a window broken); "" = the ground
    uint64_t born = 0;              // step
};
// A sound to play now (game.sound), maybe from somewhere.
struct PendingSound {
    std::string name;
    bool placed = false;
    Vector3 at;
};
// Receita de som, definida na fase com sound{} (o som e gerado, nao gravado). Apresentacao: nao muda a partida.
// indicator { value = "alert", height = 0.5, colors = { [1] = {1, 1, 0}, [2] = {1, 0, 0} } }: a ball over the
// head of any object whose value 'value' is a number with a color in the list (e.g. a soldier's state).
struct Indicator {
    std::string value;
    double height = 0.5;  // meters over the top of the object
    std::map<int, std::array<float, 3>> colors;
    std::string fill;  // a value 0 to 1 that sets the ball's size (0 = hidden); without that value, full size
};

// test_switch { name = "FREEZE", text = "Congelar soldados", key = "F5", view = false }: a test tool the owner turns
// on and off (its key in the game, a box in the editor's Ajustes panel, "switch NAME" by conversation).
// view = true: only the picture (gizmos), at once; otherwise the match reads it (game.switch), via the input queue.
struct TestSwitch {
    std::string name, text, key;
    bool view = false;
};

// gizmo { switch = "SHOW_SIGHT", shape = "cone", behavior = "soldier", range = "sight_range", angle = "sight_angle",
//         facing = "facing", color = { 1, 1, 0 } }: dots on the ground around each object with that behavior while the
// switch is on (no switch: always). x, z: values with another center for it (then on the ground there). cone: values range (m), angle (degrees to each side), facing (radians, 0 = +z). circle: range = radius.
// Drawn as see-through filled shapes with a brighter rim. shape = "arc": a thrown thing's path, values x, y, z
// (start), speed = { "vx", "vy", "vz" } (m/s), range = seconds in the air; a ring where it ends.
struct Gizmo {
    std::string on, shape, behavior, range, angle, facing, x, y, z, vx, vy, vz;
    std::array<float, 3> color = {1, 1, 0};
};

struct SoundRecipe {
    std::string name;
    std::string kind = "tone";  // "tom" (nota que se apaga) ou "ruido" (mar, vento, sopro)
    double frequency = 220, duration = 0.5, volume = 0.1, attack = 0.01;
    double smooth = 0.5;    // ruido: 0 = chiado, perto de 1 = grave e abafado
    bool loop = false;  // toca em laco desde o comeco da partida (ambiente)
    double slide = 0;   // tone: the note goes to this frequency by the end (0 = stays)
    double reach = 12;  // m: with a place, half as loud at this distance
    double at = 0;      // as a part of another: when it starts (s)
    std::string file;   // a recorded sound (from the assets folder): a file, or a folder whose files take turns
    double vary = 0;    // recorded: each time a little higher or lower (0.05 = up to 5%)
    std::vector<SoundRecipe> parts;  // a sound made of several (a shot: crack, boom, echo); its volume scales them
};
// Ceu que muda com o tempo (ex.: amanhecer): de 'de' ate 'ate' segundos, vai do environment{} para este.
struct EnvironmentChange {
    bool exists = false;
    double from = 0, to = 0;
    float sky[3] = {0, 0, 0}, fog[3] = {0, 0, 0};
    double ambient_light = 0, sun = 0;
};
struct Environment {
    float sky[3] = {0.55f, 0.7f, 0.85f};
    float fog[3] = {0.55f, 0.7f, 0.85f};
    double fog_start = 0, fog_end = 0;  // fim <= inicio: sem nevoa
    double ambient_light = 0.35, sun = 0.65;
    EnvironmentChange change;
};


// Textos por chave e idioma: strings { pt = { amanheceu = "Amanheceu" }, en = { ... } }. Falta no idioma: usa o pt.
struct Strings {
    Strings();  // ja vem com os textos dos menus da engine (pausado, continuar...); strings{} pode trocar
    std::string language = "pt";
    std::map<std::string, std::map<std::string, std::string>> by_language;
    // Texto da chave; se nao houver, a propria chave (assim rotulos escritos direto continuam valendo).
    std::string operator()(const std::string& key) const;
    bool has(const std::string& key) const;
};

// Menu do comeco da partida: cada opcao manda um comando do "jogador 0" no passo 0 (ex.: "jogadores 1").
struct StartMenu {
    bool exists = false;
    std::string title;                                       // chave de texto
    std::vector<std::pair<std::string, std::string>> options;  // chave de texto, comando
};

// Third person camera: follows an object from behind its shoulder; the mouse (or the right stick) turns it.
struct FollowCamera {
    std::string follow;   // empty = free camera (as before)
    double distance = 4.5, height = 0.7, shoulder = 0.6;  // meters
    double top = 100;                    // the eye never higher than this over the target (m): no seeing over walls
    double tilt_up = 72, tilt_down = 20;  // how far the player may tilt it (degrees)
    double aim_distance = 0, aim_turn = 0.5;  // while its value "aiming" is not 0: closer (0 = the same), slower to turn
    std::map<std::string, std::string> tuned;  // field -> tunable whose value it takes (camera { top = "CAMERA_TOP" })
};

// How the mouse and the pad steer, each with its own numbers: controls{ mouse = {...}, pad = {...} }.
struct Steering {
    double mouse_turn = 1, mouse_tilt = 1, mouse_aim = -1;  // times the engine's; while aiming, a part (< 0: camera{ aim_turn })
    double pad_turn = 103, pad_tilt = 69, pad_aim = -1;     // degrees per second with the stick all the way
    double pad_dead = 0.1, pad_dead_camera = 0.1;           // part of the way that counts as still: left, right stick
    double pad_curve = 1;                                   // > 1: the camera's stick is finer near the middle
    std::map<std::string, std::string> tuned;               // field -> tunable, as in FollowCamera
};

// Something an animated character carries on a bone (a weapon in the hand). Offset in meters, turn in
// degrees (x, y, z), both in the bone's space.
// With 'support' (the other hand), a two-handed item: it points from 'bone' to 'support' with its top up (the
// offset and turn are in that frame instead), and the support hand is pulled onto 'support_at' (in the item,
// meters): the arm bends to reach it (inverse kinematics).
struct HeldItem {
    std::string visual, texture, bone = "mixamorig:RightHand", support;
    double support_at[3] = {0, 0, 0};
    // How the support hand turns there (degrees x, y, z, about the item's axes). 0: the angle the clip gives it.
    double support_turn[3] = {0, 0, 0};
    bool has_support_at = false;
    double offset[3] = {0, 0, 0}, turn[3] = {0, 0, 0};
    double scale = 1;
};

// A clip of an animated character: FBX file, and whether it repeats (otherwise it stops on its last pose).
struct ClipFile {
    std::string file;
    bool loop = true;
    double from = 0;  // seconds into the clip where it starts (skips a run-up made for another game)
};

// Archetype: a kind of thing in the game (tree, crate, enemy). Its rules and collision stay the same;
// 'visual' is the final model (.glb or .fbx in the owner's assets folder) that replaces the blockout when present.
struct Archetype {
    std::string name, visual;
    double scale = 1;  // model size multiplier (pivot at the base of the blockout; animated: over the capsule's height)
    std::string texture;  // image with the colors of an .fbx model (palette of a static one, skin of an animated one)
    // Animated character: state -> clip, chosen by what the body does (locomotion.h): idle, walk, run, sprint,
    // jump (one clip) or jump_up, jump_loop, jump_land; "armed_<state>" while it holds its item. "armed": only the
    // upper body (from the bone 'armed_from' up) while it holds its item, over whatever the legs do.
    std::map<std::string, ClipFile> animations;
    std::string armed_from = "Spine";
    double walk_speed = 1.4, run_speed = 4.5;  // m/s at which the walk and run clips look right
    HeldItem hold;  // visual empty = holds nothing. Held (and "armed") unless the object's value "armed" is 0
};
