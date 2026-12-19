#pragma once
#include "commands.h"
#include "video.h"
#include <memory>
#include <functional>
#include <string>
#include <vector>

// Liga a simulacao (Mundo) a imagem (Desenho). So le o mundo: nao muda a partida.
struct SceneMeshes {
    int cube = 0, sphere = 0, capsule = 0;
};
std::vector<DrawItem> build_scene(const World& m, const SceneMeshes& meshes);
// Paint on the sides of placed blocks (paint.cpp), after the objects' items took their models.
void add_paint(const World& w, const SceneMeshes& meshes, std::vector<DrawItem>& scene);
// The test shapes (gizmo{}) whose switch is on, as see-through triangles (gizmos.cpp; build_overlay calls it).
void add_gizmos(const World& m, const float eye[3], std::vector<VeilVertex>& out);
// The level's lights at current positions; the beacon turns with the step.
Lighting build_lighting(const World& m, const float* near_to = nullptr);  // near_to: only so many lamps shine, the nearest to it (lighting.cpp)
void add_bulbs(const World& m, const SceneMeshes& meshes, std::vector<DrawItem>& scene);  // the glowing balls of lamp{}
struct BeaconNow {
    bool there = false;
    float at[3], way[3], angle = 0, color[3], strength = 1;  // strength: pulsing in the alarm
};
BeaconNow beacon_now(const World& m);
// The level's HUD (panels, icons, crosshair...) for a screen of this size.
// view: the camera, for what points somewhere on the screen (hurt{}); without it, only the rest.
Overlay build_overlay(const World& m, int width, int height, const View* view = nullptr);
void add_hurt(const World& m, int width, int height, const View& v, Overlay& o);

// New match from the folder's files. Level error: returns empty and explains in the error string.
std::unique_ptr<Game> new_match(const std::string& folder, std::string& error, const std::string& map = "", const std::string& base = "");

// Player command from the keys, relative to the camera (W = away from it).
// Empty = none. The walking flag remembers it was moving (to send "move 0 0" on release).
// "aim <eye x y z> <direction x y z> <trigger 0 or 1>": the line through the middle of the screen ("" = not aiming).
std::string aim_command(const PlayerInput& c, const View& v);
// "toss ex ey ez dx dy dz lift" while G / LB is held: the camera's eye, where it looks, the arc's height 0 to 1.
std::string toss_command(const View& v, float lift);
// The crosshair (crosshair{}) and the traces (game.trace): hud.cpp.
void add_crosshair(const World& m, int width, int height, Overlay& o);
// tip: where the tip of what an object holds was drawn (false: it holds nothing). After the characters are posed.
using TipOf = std::function<bool(const std::string& object, float out[3])>;
void add_traces(const World& m, const SceneMeshes& meshes, const TipOf& tip, std::vector<DrawItem>& scene);
// Bullet holes (game.mark): marks.cpp.
void add_marks(const World& m, const SceneMeshes& meshes, std::vector<DrawItem>& scene);
std::string player_command(const PlayerInput& c, const View& v, bool& walking, double key_walk = 1);  // "move x z", jump, action, crouch, attack
