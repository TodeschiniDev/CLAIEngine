// The editor's document: what game/placed.lua holds (placed objects, adjusted archetype numbers). Every change
// is a text command, the same from the panel, the mouse or the conversation; each remembers how things were
// before, so undo and redo have no limit. No screen here: tested without a window.
#pragma once
#include "power_grid.h"
#include "editing.h"
#include "world.h"
#include <array>
#include <map>
#include <sstream>
#include <string>
#include <vector>

struct EditResult {
    bool ok = true;
    std::string message;  // what happened, or what is wrong (with an example)
    bool objects = false;  // placements changed: apply_placements on the running world (no restart)
    bool restart = false;  // an undo/redo took an archetype number back: read the level again
    std::string placed;    // the object a place / copy made (to select it)
    std::vector<std::string> set;  // the pieces a command on several left (to select them)
    std::vector<std::pair<int, int>> terrain;  // chunks whose ground changed (sculpt, or its undo / redo)
    bool roads = false;                        // the roads changed: build them again
    std::string road;                          // the road a command made or changed (to select it), and its point
    int road_point = -1;
    bool patrols = false;                      // the soldiers' routes changed: update them (and the soldiers)
    std::string patrol;                        // the route a command made or changed (to select it), and its point
    int patrol_point = -1;
    bool fences = false;                       // walls or fences changed: make their blocks again
    std::string fence;                         // the one a command made or changed (to select it), its point, its gap
    int fence_point = -1, fence_gap = -1;
    // An archetype number changed: apply it to the running world now (only the picture changes).
    std::string archetype, field;
    std::vector<double> values;
};

class Edits {
public:
    void load(const World& w);  // what the level loaded from placed.lua
    // place <archetype> <x> <y> <z> [yaw] [box] | move <name> <x> <y> <z> | turn <name> <yaw> |
    // place building/<name> <x> <y> <z> [yaw]: a ready-made building (building{} of the level), all its pieces |
    // resize <name> <box> | copy <name> [dx dz] | delete <name> | adjust <archetype> <field> <numbers...> | undo | redo
    // (box: 1 number = a cube, 3 = half sides x y z)
    // sculpt <raise|lower|smooth|flatten> <x> <z> <radius> <amount> [level]: a brush dab on the ground;
    // "sculpt+" joins the previous one (a whole stroke is one undo).
    // road_new <street|highway|dirt> <width> <x> <z> | road_add <road> <x> <z> | road_move <road> <i> <x> <z> |
    // road_handle <road> <i> <hx> <hz> | road_handle <road> <i> auto | road_erase <road> <i> | road_delete <road> |
    // road_set <road> <kind> <width> | road_roundabout <x> <z> <radius> |
    // road_ring <ring> <radius> | road_sidewalk <road> <width 0..2.5>
    // patrol_new <x> <z> | patrol_add <route> <x> <z> | patrol_insert <route> <before> <x> <z> |
    // patrol_move <route> <i> <x> <z> | patrol_wait <route> <i> <seconds> | patrol_erase <route> <i> | patrol_delete <route>
    // Several at once (edits_groups.cpp). <set>: names with commas, or @Building (spaces as _):
    // shift <set> <dx> <dy> <dz> | spin <set> <degrees> [x z] | copy_set <set> <dx> <dy> <dz> | delete_set <set> |
    // group <set> <name of the building> | ungroup <set> | level_set <set> (flat ground under it)
    // renew @Building: becomes the level's ready-made one as it is now, same place and direction
    // fence_new <wall|wood|wire> <height> <x> <z> | fence_add, fence_insert, fence_move, fence_erase, fence_set, fence_close,
    // fence_gate, fence_gate_leaf, fence_gate_width, fence_gate_erase, fence_delete (edits_fences.cpp)
    // cable @Building @Source | cable @Building - | cable_all | cable_branch <line> <pole> <x> <z>: the power network (edits_cables.cpp)
    // paint <piece> <side 0..5: +x -x +y -y +z -z> <rrggbb|none> [block] | paint_inside @Building <rrggbb|none>
    // trade_blocks: the level's trade{}: blocks become their models, one undo.
    EditResult run(const std::string& command);
    int tradable() const;  // how many blocks trade_blocks would change
    // Everything as that world has it (a saved version of the map), as one command: undo brings back what was.
    EditResult replace(const World& w);
    // Buildings: pieces with the same 'group'. Names of its pieces; every building, in order; a set's text.
    std::vector<std::string> pieces_of(const std::string& group) const;
    std::vector<std::string> groups() const;
    std::string ready_made(const std::string& group) const;  // the building{} of the level it came from ("" = none)
    std::vector<std::pair<int, std::string>> levels_of(const std::string& building) const;  // its levels, in order; empty = none
    std::string set_text(const std::vector<std::string>& names) const;
    struct Bounds { double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9, z0 = 1e9, z1 = -1e9; };
    // Paint (edits_paint.cpp): a side of a block; the side of the wall it is in; the walls' sides inside a building.
    struct Side { std::string piece; int side; };
    std::vector<Side> wall_side(const std::string& name, int side) const;
    std::vector<Side> inside_of(const std::vector<std::string>& names) const;
    std::array<std::array<double, 3>, 4> corners(const Side& side) const;
    Bounds bounds(const std::vector<std::string>& names) const;
    std::string to_lua() const;  // the whole placed.lua (without what is the base's)
    // The map's lot holds a base (edits_base.cpp, base_file.h): base_lot <x> <z> <width> <depth> [edge] | base_lot off.
    // What is on the lot is the base's: written in <map>/base.base, not in placed.lua nor patrols/.
    // Where an invasion starts and its border (the Invasão tool): base_entry_add <x> <z> | base_entry_move <i> <x> <z> |
    // base_entry_erase <i> | base_border_add <x> <z> [after i] | base_border_move <i> <x> <z> | base_border_erase <i> | base_border_clear
    bool has_base() const { return doc.base.on; }
    const BaseLot& base() const { return doc.base; }
    std::string base_text() const;
    void save_base(const std::string& folder) const;  // <folder>/bases/<name>.base and atual.txt written, or the base gone when off
    bool in_base(const Placement& p) const;
    bool in_base(const Fence& f) const;
    bool in_base(const Patrol& p) const;
    std::vector<Patrol> map_patrols(const std::vector<Patrol>& all) const;  // those not on the lot
    // The sculpting as the terrain should use it now (null = none).
    std::shared_ptr<const TerrainLayer> layer() const;
    // Writes the tile files changed since the last call into <folder>/terrain/ (an empty tile: its file goes).
    void save_terrain(const std::string& folder);
    const std::vector<Road>& roads() const { return doc.roads; }
    const Road* road(const std::string& name) const;
    // Writes the road files changed since the last call into <folder>/roads/ (a deleted road: its file goes).
    void save_roads(const std::string& folder);
    const std::vector<Fence>& fences() const { return doc.fences; }  // edits_fences.cpp
    const Fence* fence(const std::string& name) const;
    // Power network (edits_cables.cpp, power_grid.h): the level's rule; the buildings that give power; a line touching a
    // building; the other buildings on its network; the sources among them (itself when it is one).
    const CableRule& cable_rule() const { return cable_rules; }
    bool source(const std::string& group) const;
    bool alone(const std::string& group) const;  // cables{ alone }: own power, not linked by itself
    std::vector<std::string> sources() const;
    const Fence* cable_of(const std::string& group) const;
    std::vector<std::string> network(const std::string& group) const;
    std::vector<std::string> powered_by(const std::string& group) const;
    PowerGrid power_nets() const;
    // Its rules (edits_cable_rules.cpp): a road's edge too near; the connection point of the building at a pole there (the
    // nearest within POWER_NEAR); the ones a building's poles reach; why a pole can't go there ("" = it can); would a line
    // starting there have power?
    bool near_road(double x, double z) const;
    const Placement* power_spot(const std::string& group, double x, double z) const;
    std::vector<const Placement*> plugged(const std::string& group) const;
    std::string pole_problem(double x, double z) const;
    bool in_ring(double x, double z) const;  // within POWER_NEAR of a connection point, not at its spot
    // The wire from a to b of a line that high would pass lower than CABLE_CLEAR over the ground (ground: set by the editor).
    bool wire_low(const FencePoint& a, const FencePoint& b, double height) const;
    void over_hills(std::vector<FencePoint>& points) const;
    // Walls keep walls{ clear } m from buildings (edits_wall_rules.cpp): a new nearness ("" = none); a wall point there too near.
    std::string wall_problem(const std::vector<Fence>& was, const std::vector<Placement>& placed_was) const;
    bool near_building(double x, double z) const;
    bool by_walls(const std::string& group) const;
    bool on_wall(double x, double z) const;  // a power pole there would stand on a wall (within 1 m of one)  // walls{ beside }: it stands by the walls (a guard post)  // a line's wire too low over a hill: a pole more at the top
    GroundAt ground;
    bool pole_powered(double x, double z) const;
    const std::vector<Patrol>& patrols() const { return doc.patrols; }
    const Patrol* patrol(const std::string& name) const;
    // Writes the route files changed since the last call into <folder>/patrols/ (a deleted route: its file goes).
    void save_patrols(const std::string& folder);
    const std::vector<Placement>& placed() const { return doc.placed; }
    const std::vector<Adjustment>& adjustments() const { return doc.adjustments; }
    const Placement* find(const std::string& name) const;
    void rest(const std::string& name, double y);  // its height, in the step of the last command (Editor::rest_loose)
    bool can_undo() const { return !past.empty(); }
    bool can_redo() const { return !future.empty(); }

private:
    struct Doc {
        std::vector<Placement> placed;
        std::vector<Adjustment> adjustments;
        TerrainTiles terrain;
        std::vector<Road> roads;
        std::vector<Patrol> patrols;
        std::vector<Fence> fences;
        BaseLot base;
    };
    std::map<std::string, std::vector<Placement>> buildings;  // building{} of the level
    std::map<std::string, std::pair<std::string, int>> levels;  // building{ of, level }
    std::vector<Trade> trades;
    std::vector<Road> saved_roads;  // the roads as the files have them
    std::vector<Patrol> saved_patrols;
    EditResult road_command(const std::string& verb, std::istringstream& in);
    EditResult patrol_command(const std::string& verb, std::istringstream& in);  // edits_patrols.cpp
    EditResult fence_command(const std::string& verb, std::istringstream& in);  // edits_fences.cpp
    std::string fences_lua() const;
    std::string next_fence() const;
    EditResult cable_command(const std::string& verb, std::istringstream& in);  // edits_cables.cpp
    void link(const std::string& from, const std::string& to);  // a new line from it to the nearest pole of to's network (or to it)
    void unlink(const std::string& group);  // the lines that end at it go
    bool try_link(const std::string& from, const std::string& to);  // link, unless it breaks a rule (edits_cable_rules.cpp)
    std::vector<const Placement*> parts(const std::string& group) const;
    std::string nearest_source(const std::string& group) const;
    void follow_cables(const std::string& verb, const Doc& before);  // buildings renamed, moved, gone, new
    std::string cable_problem(const std::vector<Fence>& was, const std::vector<Placement>& placed_was) const;  // "" = the rules hold
    CableRule cable_rules;
    WallRule wall_rules;
    EditResult paint_command(const std::string& verb, std::istringstream& in);  // edits_paint.cpp
    EditResult renew_command(std::istringstream& in);  // edits_renew.cpp
    EditResult base_command(std::istringstream& in);   // edits_base.cpp
    EditResult base_point_command(const std::string& verb, std::istringstream& in);
    EditResult base_slot_edit(const std::string& verb, std::istringstream& in);  // base_new, base_name
    EditResult set_command(const std::string& verb, std::istringstream& in);  // edits_groups.cpp
    void join(Placement& p) const;  // a loose piece put inside a building becomes part of it
    EditResult changed_from(const Doc& before) const;
    TerrainConfig rules;            // the level's terrain without the sculpting and the roads (for smooth and flatten)
    uint32_t version = 1000000;     // above the numbers the tiles got when read from the files
    TerrainTiles saved;             // the tiles as the files have them
    Doc doc;
    std::vector<Doc> past, future;
    Placement* find_mut(const std::string& name);
    std::string next_name() const;
};
