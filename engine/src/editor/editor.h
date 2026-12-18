// The editor inside the game window (Tab): free camera, pick and drag placed objects with the mouse, keys for
// turning, deleting, undo and redo. Everything it changes goes through Edits as a text command. No screen
// library here (the panels are in editor_ui.cpp, the drawing in editor_panel.cpp).
#pragma once
#include "notebook.h"
#include "edits.h"
#include "video.h"
#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

class Editor {
public:
    bool on = false;
    bool paths_stale = false;     // pieces changed with the editor open: the soldiers' paths are remade on closing it
    std::string refresh_paths(World& w);  // remakes them if stale; "" or what went wrong
    Edits edits;
    std::string selected;         // name of the selected placed object ("" = none)
    // Several at once (group_tool.cpp): a click on a piece of a building chooses the whole building; a double
    // click goes inside it (clicks then choose one piece, until one lands outside). Shift+click adds or takes
    // out; Shift+drag: everything in the rectangle. Holds 'selected' too; empty with one piece or none.
    std::vector<std::string> chosen;
    std::string inside;           // the building gone into
    bool many() const { return chosen.size() > 1; }
    std::string chosen_building() const;  // its name, when that and nothing else is chosen
    void choose_all();  // Ctrl+A: every placed piece
    void choose(const std::string& name, bool alone = false);  // alone: only this piece, also in a building
    void choose_set(std::vector<std::string> names);
    std::string copy_beside(const World& w) const;  // the command that copies them to their side
    // A click on a character (or on a patrol point: its soldier) opens a window with its game numbers.
    struct TimeBar { uint64_t first = 0, last = 0, now = 0; bool back = false, watching = false, slow = false; };  // the time bar (app's rewind): steps kept, shown
    TimeBar time;
    std::string inspected;
    int inspected_point = -1;     // the patrol point clicked (-1 = the character itself)
    std::string place_archetype;  // what "place" puts down (chosen in the panel)
    std::string message;          // last thing that happened, for the panel
    bool center_hit = false;      // the ground under the middle of the screen
    float center[3] = {0, 0, 0};
    bool click_places = false;    // the Colocar tool (placing.cpp)
    enum class Tool { pick, place, brush, road, patrol, paint, fence, invade };
    Tool tool() const;
    void use_tool(Tool t);
    struct OpenPanels {  // the ones with an icon on the bar; all closed at first
        bool objects = false, tuning = false, time = false, models = false, help = false, steps = false, notes = false, ideas = false;
        bool versions = false;  // by conversation: opens the menu once
    } open;
    Notebook notebook;  // the owner's next steps and notes
    bool placing() const;         // a piece is in the hand: clicks place it (Esc lets it go)
    bool ghost = false;           // it shows at ghost_at, turned by place_yaw (Q/E), place_lift over what holds it
    float ghost_at[3] = {0, 0, 0}, place_yaw = 0, place_lift = 0;
    // The button held after the click (owner, 17/12/2026): the piece stays at hold_at and turns toward the mouse
    // (15 degrees, 5 without the grid); let go: it is put down. Esc while holding: not put.
    bool holding = false;
    float hold_at[3] = {0, 0, 0};
    void open_view(View& view) const;  // the camera when the editor opens
    // Grid (G turns it on and off): places and drags land on points every grid_step meters (the urban kit is
    // 2 m wide, pivot on a corner: walls meet with no gap), heights in steps of 25 cm (rounded down: a piece
    // on a slope goes a little into the ground, never floats); Q/E turn 90 degrees; Page Up/Down raise and
    // lower by floor_step (one floor); Ctrl+D puts the copy right after the piece, along its width.
    // Without the grid: free spots, 15 degrees, 25 cm, copy beside.
    bool grid = true;
    bool contours = false;  // height lines on the ground (L)
    float grid_step = 2, floor_step = 3;
    void snap(float p[3]) const;
    // After a command that put, moved or sculpted: loose kit models onto what is below (resting.cpp).
    void rest_loose(World& w, const std::map<std::string, Placement>& before, const std::string& command);
    // Terrain brush (panel): while one is chosen, the left button sculpts the ground instead of picking.
    // raise / lower: brush_strength meters per second at the middle; smooth / flatten: how fast it gets there
    // (flatten: to the height where the stroke began). A stroke is one undo.
    enum Brush { none, raise, lower, smooth, flatten, clear, grow };  // the last two: the trees and rocks, not the ground
    Brush brush = none;
    float brush_radius = 4, brush_strength = 1;
    bool brush_hit = false;
    float brush_at[3] = {0, 0, 0};
    // Road tool (panel): click on the ground adds a point to the chosen road (or starts one), drag moves a
    // point or a handle of the chosen road, Delete takes the chosen point out. New roads: road_kind, road_width.
    bool road_tool = false;
    std::string road;          // the chosen road ("" = the next click starts a new one)
    int road_point = -1;       // its chosen point
    std::string road_kind = "street";
    float road_width = 8;
    // Patrol tool (patrol_tool.cpp): click on the ground adds a point to the chosen route (or starts one: a new
    // soldier), drag moves a point, right click (or Delete) takes the point out, Shift: the whole route.
    bool patrol_tool = false;
    bool tuning_changed = false;  // "tune" changed a game number: the app writes game/tuning.lua
    std::string patrol;     // the chosen route ("" = the next click starts a new one)
    int patrol_point = -1;  // its chosen point
    // Pintar (paint_tool.cpp): a click paints one side of a wall, only that block's side, or the inside of the building.
    bool paint_tool = false, paint_remove = false;
    int paint_mode = 0;
    float paint_color[3] = {0.85f, 0.78f, 0.62f};
    // Muros (fence_tool.cpp): clicks add points, drag moves one; fence_gate armed: clicks on walls open gaps.
    bool fence_tool = false, fence_gate = false;
    // Invasão (invade_tool.cpp): the base's entries (where an invasion starts) or its border (leaving it wins): click adds,
    // drag moves, right click takes out. invade_border: which of the two the clicks change.
    bool invade_tool = false, invade_border = false;
    int invade_point = -1;  // the chosen border point: a click adds after it
    std::string fence, fence_look = "wall";  // the chosen one ("" = the next click starts one), and the kind of the next
    int fence_point = -1, fence_gap = -1;    // its chosen point and gap
    float fence_height = 2.85f, gate_width = 4;
    bool gate_leaf = true;  // a new gap gets a gate that opens
    // Balão (road_roundabout_tool.cpp): on, the next click on a junction makes a ring of this radius there.
    bool roundabout = false;
    float roundabout_radius = 16;
    // "Posicao inicial" (editor_player.cpp): armed, the next click on the ground puts the player there. Kept in
    // <folder>/player_start.txt: a restart and the next opening of the game start there.
    // Only the window reads it (tests and replays start where the level says).
    bool player_pick = false, start_hit = false;
    float start_at[3] = {0, 0, 0};  // under the mouse while armed
    std::array<float, 3> player_at{};
    bool player_moved = false;
    std::string folder;  // the game folder (set by the window); empty: nothing is kept
    void player_start(World& w);
    std::string player_where(const World& w) const;  // "; jogador em x .. y .. z .." (for the messages)
    bool player_input(const World& w, const Controls& c, const float from[3], const float dir[3], std::vector<std::string>& out);
    EditResult player_command(const std::string& command, World& w);
    EditResult tune_command(const std::string& command, World& w);  // editor_tuning.cpp
    // The character under the mouse ray (a ball around its body): name and how far, or "" (editor_tuning.cpp).
    std::string pick_character(const World& w, const float from[3], const float dir[3], float& along) const;
    void inspect_click(const World& w, Controls& c, const float from[3], const float dir[3]);
    bool roundabout_input(const World& w, const Controls& c, const View& view, int width, int height, std::vector<std::string>& out);
    // Half sides of the archetype's model (its scale included), for the collision box; false = not known
    // (no model file): a cube. Set by the window (the models are in the drawing side).
    std::function<bool(const std::string& archetype, float half[3])> measure;
    std::function<bool(const std::string& object, float hips[3])> drawn;  // where a character is drawn (in a climb, far from its body)
    // The model's box: its middle seen from the pivot, and half sides (the faces a piece sticks to; none: the
    // collision box, middle on the pivot).
    std::function<bool(const std::string& archetype, float middle[3], float half[3])> extent;
    std::function<bool(const std::string& archetype)> centered;  // a prop (pivot in the middle): off the grid on top of pieces
    std::string assets;                  // the owner's assets folder (where the kits' pieces are)
    std::vector<std::string> catalog;    // what can be placed: still archetypes and kit pieces ("city/SM_Door")

    // Tab: turns edit mode on or off. The first time, reads what the level loaded from placed.lua; each time,
    // lists what can be placed (the kits' folders may have new pieces).
    void toggle(World& w);
    // Edit mode, every frame: flying camera (right button aims and with Q/E goes down/up, W goes where it aims) and
    // mouse (click picks, or places with click_places; drag moves on the ground), Q/E turn, Page Up/Down,
    // G grid, Delete deletes, Ctrl+D copies, Ctrl+Z/Ctrl+Y. Returns the commands to run.
    std::vector<std::string> input(const World& w, View& view, const Controls& c, float dt, int width, int height);
    // Runs a command and applies it to the running world (objects and archetype numbers; no restart). The
    // caller writes placed.lua, and starts the match again only when the result asks (restart).
    void reload(const World& w) { edits.load(w), loaded = true; }  // another map opened: the editor starts from it
    EditResult run(const std::string& command, World& w);
    // "place <archetype> x y z <yaw> <box>" with the box of the model when it is known.
    std::string place_command(float x, float y, float z) const;
    // Markers over the selected object and where a dragged one will land.
    void markers(const World& w, int cube_mesh, std::vector<DrawItem>& scene) const;
    // Arrows and ring over the selected object (gizmo.cpp), and the road tool's points and handles, as lines in
    // window pixels drawn by the panels on top of everything.
    struct Line {
        float x0, y0, x1, y1;
        uint32_t color;  // 0xAABBGGRR
        float thick;
    };
    std::vector<Line> gizmo_lines;
    struct Label {  // text over the game (the road tool's numbers), in window pixels
        float x, y;
        std::string text;
    };
    std::vector<Label> gizmo_labels;
    bool frame_selected = false;  // F (panels): the camera goes to the selected object
    int picture_width = 0, picture_height = 0;  // the game's picture in pixels (set by input), for the gizmo

    // snap_tool.cpp. Placed or dragged, a piece sticks to the pieces beside it: within STICK of touching or of
    // lining up, face to face or flush, when turned like them (Alt held: it does not, 'loose'). B or End: what is
    // chosen sits down on what is under it (the ground, a floor), several as one (a building keeps its shape).
    bool loose = false;
    void stick(const World& w, const std::string& archetype, float yaw, const double half[3], const std::string& ignore, float at[3]) const;
    void settle(const World& w, std::vector<std::string>& out) const;
private:
    // The editor by conversation (editor_show.cpp): tools, panels and a pretended mouse, to see it in pictures.
    std::string show_command(const std::string& command);
    Controls pretended(const Controls& real, int width, int height);
    bool pretend = false, pretend_click = false, pretend_ctrl = false, pretend_bring = false, pretend_settle = false;
    float pretend_at[2] = {0, 0};
    bool just_opened = false;  // Tab: the first frame moves the camera away (open_view)
    bool loaded = false, dragging = false, drag_hit = false, painting = false;
    float paint_level = 0, paint_wait = 0;
    // The brush's part of input (brush.cpp): the stroke under the mouse ray.
    void brush_input(const World& w, const Controls& c, float dt, const float from[3], const float dir[3], std::vector<std::string>& out);
    // The road tool's part of input (road_tool.cpp): its points and handles go into gizmo_lines.
    int road_drag = 0, road_hover = 0;  // 0 nothing, 1 a point, 2 / 3 the out / in handle of the chosen point
    std::string hover_road;
    int hover_point = -1;
    bool road_near = false;  // the mouse is just beside a point or handle: a click does nothing
    float road_at[3] = {0, 0, 0};
    bool road_hit = false;
    float right_travel = 0;  // the right button looks around when dragged; a click without moving deletes
    bool right_held = false;
    bool right_click(const Controls& c);
    void road_input(const World& w, const Controls& c, const View& view, int width, int height, std::vector<std::string>& out);
    bool at_start(const Road* r) const;
    void patrol_input(const World& w, const Controls& c, const View& view, int width, int height, std::vector<std::string>& out);
    void invade_input(const World& w, const Controls& c, const View& view, int width, int height, std::vector<std::string>& out);
    int invade_drag = 0, invade_hover = -1;
    bool block_side(const World& w, const float from[3], const float dir[3], std::string& piece, int& side) const;
    void paint_input(const World& w, const Controls& c, const View& view, int width, int height, std::vector<std::string>& out);
    std::string fence_under(const World& w, const float from[3], const float dir[3], bool& hit, float place[3]) const;
    void fence_input(const World& w, const Controls& c, const View& view, int width, int height, std::vector<std::string>& out);
    bool fence_drag = false;
    int fence_hover = -1, gap_hover = -1;  // the point or the gap under the mouse, of hover_fence
    std::string hover_fence;
    int patrol_drag = 0, patrol_hover = -1;  // patrol_drag: 1 while a point is dragged; patrol_hover: the point under the mouse
    std::string hover_patrol;
    // Where a new or dragged point lands (road_snap.cpp): 'anchor' is the point it joins (-1 none), 'back' the
    // one before the anchor (-1 none), 'self' the point being dragged (-1 none). Draws guides and the numbers.
    void road_snap(const World& w, const View& view, int width, int height, const Controls& c, int anchor, int back, int self, float at[3]);
    int insert_at(const Road* r) const;
    float drag_at[3] = {0, 0, 0}, press_x = 0, press_y = 0;
    // group_tool.cpp: the mouse picks and drags (one piece or several), the keys on several, and how far what is
    // being dragged is from where it was (meters, degrees about 'middle').
    void pick_input(const World& w, const Controls& c, float dt, const float from[3], const float dir[3], bool free_click, std::vector<std::string>& out);
    bool set_keys(const World& w, const Controls& c, std::vector<std::string>& out);
    void bring(const World& w, const float from[3], const float dir[3], std::vector<std::string>& out);  // M: to where the mouse points
    void set_lines(const View& view, int width, int height);
    void frame_pieces(const World& w, const View& view, const Controls& c, int width, int height);
    EditResult version_command(const std::string& command, World& w);  // versions.cpp
    EditResult bases_command(const std::string& command, World& w);    // editor_bases.cpp: the map's bases
    void set_middle(float out[3]) const;
    static float ground_at(const World& w, float x, float z);
    struct Moved { bool on = false; float by[3] = {0, 0, 0}, turn = 0, middle[3] = {0, 0, 0}; } moved;
    void show_moved(const World& w, std::vector<DrawItem>& scene) const;
    bool set_drag = false, frame_drag = false;
    float press_at[3] = {0, 0, 0}, since_press = 1;
    std::string frame_in;  // the building we were inside of when the rectangle began
    std::string pressed;  // the piece of the last click (for the double click)
    // The gizmo (gizmo.cpp): 0 none, 1-3 arrow x/y/z, 4 ring. Returns true when the press was on it.
    int gizmo_hover = 0, gizmo_drag = 0;
    float gizmo_from[4] = {0, 0, 0, 0}, gizmo_now[4] = {0, 0, 0, 0}, gizmo_grab = 0;  // x y z yaw
    bool gizmo_input(const View& view, const Controls& c, int width, int height, std::vector<std::string>& out);
    // First point of the ground on the ray (terrain, or the plane y = 0 without terrain{}).
    static bool ground_hit(const World& w, const float from[3], const float dir[3], float out[3]);
    std::string pick(const World& w, const float from[3], const float dir[3]) const;
    void place_input(const World& w, const Controls& c, const float from[3], const float dir[3], std::vector<std::string>& out);
    bool land(const World& w, const float from[3], const float dir[3], const std::string& archetype, const std::string& ignore, float out[3]) const;
};

// A command about the map's bases (bases, base_open, base_new, base_copy, base_rename, base_delete): editor_bases.cpp.
bool base_slot_command(const std::string& command);
