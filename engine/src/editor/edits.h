// The editor's document: what game/placed.lua holds (placed objects, adjusted archetype numbers). Every change
// is a text command, the same from the panel, the mouse or the conversation; each remembers how things were
// before, so undo and redo have no limit. No screen here: tested without a window.
#pragma once
#include "editing.h"
#include "world.h"
#include <string>
#include <vector>

struct EditResult {
    bool ok = true;
    std::string message;  // what happened, or what is wrong (with an example)
    bool objects = false;  // placements changed: apply_placements on the running world (no restart)
    bool restart = false;  // an undo/redo took an archetype number back: read the level again
    std::string placed;    // the object a place / copy made (to select it)
    std::vector<std::pair<int, int>> terrain;  // chunks whose ground changed (sculpt, or its undo / redo)
    // An archetype number changed: apply it to the running world now (only the picture changes).
    std::string archetype, field;
    std::vector<double> values;
};

class Edits {
public:
    void load(const World& w);  // what the level loaded from placed.lua
    // place <archetype> <x> <y> <z> [yaw] [box] | move <name> <x> <y> <z> | turn <name> <yaw> |
    // resize <name> <box> | copy <name> [dx dz] | delete <name> | adjust <archetype> <field> <numbers...> | undo | redo
    // (box: 1 number = a cube, 3 = half sides x y z)
    // sculpt <raise|lower|smooth|flatten> <x> <z> <radius> <amount> [level]: a brush dab on the ground;
    // "sculpt+" joins the previous one (a whole stroke is one undo).
    EditResult run(const std::string& command);
    std::string to_lua() const;  // the whole placed.lua
    // The sculpting as the terrain should use it now (null = none).
    std::shared_ptr<const TerrainLayer> layer() const;
    // Writes the tile files changed since the last call into <folder>/terrain/ (an empty tile: its file goes).
    void save_terrain(const std::string& folder);
    const std::vector<Placement>& placed() const { return doc.placed; }
    const std::vector<Adjustment>& adjustments() const { return doc.adjustments; }
    const Placement* find(const std::string& name) const;
    bool can_undo() const { return !past.empty(); }
    bool can_redo() const { return !future.empty(); }

private:
    struct Doc {
        std::vector<Placement> placed;
        std::vector<Adjustment> adjustments;
        TerrainTiles terrain;
    };
    TerrainConfig rules;            // the level's terrain without the sculpting (for smooth and flatten)
    uint32_t version = 1000000;     // above the numbers the tiles got when read from the files
    TerrainTiles saved;             // the tiles as the files have them
    Doc doc;
    std::vector<Doc> past, future;
    Placement* find_mut(const std::string& name);
    std::string next_name() const;
};
