#include "editing.h"
#include "collision_mesh.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {

// Where each field's numbers live in the archetype.
std::vector<double*> slots(Archetype& a, const std::string& field) {
    HeldItem& h = a.hold;
    if (field == "scale") return {&a.scale};
    if (field == "walk_speed") return {&a.walk_speed};
    if (field == "run_speed") return {&a.run_speed};
    if (field == "hold.offset") return {&h.offset[0], &h.offset[1], &h.offset[2]};
    if (field == "hold.turn") return {&h.turn[0], &h.turn[1], &h.turn[2]};
    if (field == "hold.scale") return {&h.scale};
    if (field == "hold.support_at") return {&h.support_at[0], &h.support_at[1], &h.support_at[2]};
    if (field == "hold.support_turn") return {&h.support_turn[0], &h.support_turn[1], &h.support_turn[2]};
    return {};
}

}  // namespace

bool kit_archetype(const World& w, const std::string& name, Archetype& a) {
    const size_t slash = name.find('/');
    if (slash == std::string::npos) return false;
    auto kit = w.kits.find(name.substr(0, slash));
    const std::string piece = name.substr(slash + 1);
    if (kit == w.kits.end() || piece.empty() || piece.find('/') != std::string::npos) return false;
    a = Archetype{};
    a.name = name, a.visual = kit->second.folder + "/" + piece + ".fbx", a.scale = kit->second.scale;
    if (piece.find("_Glass") != std::string::npos) a.glass = piece.find("Bulletproof") != std::string::npos ? 2 : 1;  // a pane (ART_GUIDE words)
    return true;
}

bool ensure_archetype(World& w, const std::string& name) {
    if (w.archetypes.count(name)) return true;
    Archetype a;
    if (!kit_archetype(w, name, a)) return false;
    w.archetypes[name] = a;
    return true;
}

std::string collision_path(const std::string& game_folder, const std::string& archetype) {
    return game_folder + "/collision/" + archetype + ".col";
}

const CollisionMesh* collision_for(World& w, const std::string& archetype) {
    auto it = w.collisions.find(archetype);
    if (it != w.collisions.end()) return it->second.get();
    const std::string path = collision_path(w.folder, archetype);
    if (w.folder.empty() || !std::filesystem::exists(path)) return nullptr;
    auto c = std::make_shared<CollisionMesh>();
    std::ifstream f(path, std::ios::binary);
    std::stringstream text;
    text << f.rdbuf();
    const std::string problem = read_collision(text.str(), *c);
    if (!problem.empty()) throw std::runtime_error(path + ": " + problem);
    w.collisions[archetype] = c;
    return c.get();
}

Object placed_object(World& w, const Placement& p) {
    Object o;
    o.name = p.name, o.archetype = p.archetype, o.movable = false;
    if (auto a = w.archetypes.find(p.archetype); a != w.archetypes.end())
        for (int i = 0; i < 3; i++) o.color[i] = a->second.color[i];
    o.shape = collision_for(w, p.archetype) ? ShapeKind::mesh : ShapeKind::box;
    o.half_x = p.box[0], o.half_height = p.box[1], o.half_z = p.box[2];
    o.origin = {p.x, p.y + p.box[1], p.z};
    o.yaw = p.yaw * 3.14159265358979323846 / 180;
    return o;
}

void apply_placements(World& w, const std::vector<Placement>& next) {
    auto has = [](const std::vector<Placement>& list, const Placement& p) {
        return std::any_of(list.begin(), list.end(), [&](Placement q) { return q.paint = p.paint, q.spot = p.spot, q == p; });  // paint is only the picture
    };
    for (const Placement& p : w.placed)
        if (!has(next, p)) w.to_destroy.push_back(p.name);
    apply_requests(w);  // out first: a changed object comes back with the same name
    for (const Placement& p : next)
        if (!has(w.placed, p) && !power_point(w, p) && ensure_archetype(w, p.archetype)) w.to_create.push_back(placed_object(w, p));
    apply_requests(w);
    w.placed = next;
}

const std::vector<AdjustableField>& adjustable_fields() {
    static const std::vector<AdjustableField> list = {
        {"scale", 1},       {"walk_speed", 1},      {"run_speed", 1},       {"hold.offset", 3},
        {"hold.turn", 3},   {"hold.scale", 1},      {"hold.support_at", 3}, {"hold.support_turn", 3},
    };
    return list;
}

std::string adjust_archetype(Archetype& a, const std::string& field, const std::vector<double>& values) {
    const std::vector<double*> to = slots(a, field);
    if (to.empty()) {
        std::string names;
        for (const AdjustableField& f : adjustable_fields()) names += std::string(names.empty() ? "" : ", ") + f.name;
        return "campo '" + field + "' nao pode ser ajustado (pode: " + names + ")";
    }
    if (values.size() != to.size())
        return "'" + field + "' leva " + std::to_string(to.size()) + " numero(s), vieram " + std::to_string(values.size());
    for (size_t i = 0; i < to.size(); i++) *to[i] = values[i];
    if (field == "hold.support_at") a.hold.has_support_at = true;
    return "";
}

std::vector<double> archetype_numbers(const Archetype& a, const std::string& field) {
    std::vector<double> r;
    for (double* p : slots(const_cast<Archetype&>(a), field)) r.push_back(*p);
    return r;
}
