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
    bool reload = false;  // objects changed: write placed.lua and start the match again
    // An archetype number changed: apply it to the running world now (only the picture changes).
    std::string archetype, field;
    std::vector<double> values;
};

class Edits {
public:
    void load(const World& w);  // what the level loaded from placed.lua
    // place <archetype> <x> <y> <z> [yaw] [size] | move <name> <x> <y> <z> | turn <name> <yaw> |
    // resize <name> <size> | delete <name> | adjust <archetype> <field> <numbers...> | undo | redo
    EditResult run(const std::string& command);
    std::string to_lua() const;  // the whole placed.lua
    const std::vector<Placement>& placed() const { return doc.placed; }
    const std::vector<Adjustment>& adjustments() const { return doc.adjustments; }
    const Placement* find(const std::string& name) const;
    bool can_undo() const { return !past.empty(); }
    bool can_redo() const { return !future.empty(); }

private:
    struct Doc {
        std::vector<Placement> placed;
        std::vector<Adjustment> adjustments;
    };
    Doc doc;
    std::vector<Doc> past, future;
    Placement* find_mut(const std::string& name);
    std::string next_name() const;
};
