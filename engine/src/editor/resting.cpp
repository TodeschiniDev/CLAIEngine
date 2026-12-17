// Nothing loose floats (owner, 17/12/2026: a base lamp in the air; the player editing his base must not get that). A model
// of a kit (archetype "kit/name": a lamp post, a barrier, a crate) outside the buildings that a command put, moved, copied
// or resized, or that stands where the ground was sculpted, rests on what is under its middle: the ground, a sidewalk or
// another piece (it sinks with a lowered ground, rises with a raised one). Blocks stay where they are put: the owner builds
// buildings with them, a roof before its walls. Inside a building pieces join it (Edits::join) and keep their place.
#include "editor.h"
#include "still_hit.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace {

constexpr double GAP = 0.03;  // m: this off its support is resting already

bool shifted(const Placement& a, const Placement& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z || a.yaw != b.yaw || a.box[0] != b.box[0] || a.box[1] != b.box[1] || a.box[2] != b.box[2];
}

}  // namespace

void Editor::rest_loose(World& w, const std::map<std::string, Placement>& before, const std::string& command) {
    double area[3];  // a sculpt's x, z, radius
    std::istringstream words(command);
    std::string verb, mode;
    words >> verb;
    const bool sculpt = verb.rfind("sculpt", 0) == 0 && words >> mode >> area[0] >> area[1] >> area[2];
    static const char* const MOVES[] = {"place", "move", "turn", "resize", "copy", "shift", "spin", "copy_set"};
    if (!sculpt && std::find(std::begin(MOVES), std::end(MOVES), verb) == std::end(MOVES)) return;
    const double* brush = sculpt ? area : nullptr;
    std::vector<std::string> loose;
    for (const Placement& p : edits.placed()) {
        if (!p.group.empty() || p.archetype.find('/') == std::string::npos) continue;
        const auto b = before.find(p.name);
        const bool sculpted = brush && std::hypot(p.x - brush[0], p.z - brush[1]) < brush[2] + std::max(p.box[0], p.box[2]);
        if (b == before.end() || shifted(b->second, p) || sculpted) loose.push_back(p.name);
    }
    if (loose.empty()) return;
    bool changed = false;
    for (const std::string& name : loose) {
        const Placement& p = *edits.find(name);
        const double soil = w.terrain.enabled ? terrain_height(w.terrain, p.x, p.z) : 0;
        const double from = std::max(p.y, soil) + 0.3;
        const Hit h = still_hit(w, {p.x, from, p.z}, {p.x, std::min(p.y, soil) - 2, p.z}, loose);
        const double rest = h.any ? h.at.y : soil;
        if (std::fabs(rest - p.y) > GAP) edits.rest(name, rest), changed = true;
    }
    if (changed) apply_placements(w, edits.placed());
}
