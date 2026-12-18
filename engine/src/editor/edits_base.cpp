// The map's lot holds a base (base_file.h): what is the base's, and its file as the editor has it now.
#include "base_file.h"
#include "base_slots.h"
#include "edits.h"
#include "edits_text.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

namespace {

bool nature(const Placement& p) { return p.archetype.rfind("nature/", 0) == 0; }  // trees, rocks: the map's, as its ground

}  // namespace

bool Edits::in_base(const Placement& p) const {
    if (!doc.base.on) return false;
    if (p.group.empty()) return doc.base.inside(p.x, p.z) && !nature(p);
    for (const Placement& q : doc.placed)  // a building is where its first piece is: all of it on one side
        if (q.group == p.group) return doc.base.inside(q.x, q.z) && !nature(q);
    return false;
}

bool Edits::in_base(const Fence& f) const {
    return doc.base.on && !f.points.empty() && std::all_of(f.points.begin(), f.points.end(), [&](const FencePoint& q) { return doc.base.inside(q.x, q.z); });
}

bool Edits::in_base(const Patrol& p) const {
    return doc.base.on && !p.points.empty() && std::all_of(p.points.begin(), p.points.end(), [&](const PatrolPoint& q) { return doc.base.inside(q.x, q.z); });
}

std::vector<Patrol> Edits::map_patrols(const std::vector<Patrol>& all) const {
    std::vector<Patrol> mine;
    for (const Patrol& p : all)
        if (!in_base(p)) mine.push_back(p);
    return mine;
}

std::string Edits::base_text() const {
    BaseFile b;
    b.lot = doc.base;
    for (auto* points : {&b.lot.entries, &b.lot.border})
        for (FencePoint& q : *points) q.x -= doc.base.x, q.z -= doc.base.z;
    const BaseLot& l = doc.base;
    auto here = [&](Placement p) { return p.x -= l.x, p.y -= l.y, p.z -= l.z, p.name.clear(), p; };
    std::vector<std::string> done;
    for (const Placement& p : doc.placed) {
        if (!in_base(p)) continue;
        if (p.group.empty()) {
            b.pieces.push_back(here(p));
            continue;
        }
        if (std::find(done.begin(), done.end(), p.group) != done.end()) continue;
        done.push_back(p.group);
        std::vector<const Placement*> there;
        for (const Placement& q : doc.placed)
            if (q.group == p.group) there.push_back(&q);
        // A ready-made building as the game has it: its name and place. Changed in any way: its pieces.
        if (const std::string name = ready_made(p.group); !name.empty() && name.find(' ') == std::string::npos) {
            const std::vector<Placement>& ready = buildings.at(name);
            double at[4];
            building_spot(there, ready, at);
            std::vector<Placement> made = building_pieces(ready, name, at[0], at[1], at[2], at[3], p.group);
            std::vector<const Placement*> left = there;
            for (const Placement& q : made) {
                auto same = std::find_if(left.begin(), left.end(), [&](const Placement* o) { return same_piece(*o, q); });
                if (same == left.end()) break;
                left.erase(same);
            }
            if (left.empty() && made.size() == there.size()) {
                b.buildings.push_back({name, at[0] - l.x, at[1] - l.y, at[2] - l.z, at[3], p.group});
                continue;
            }
        }
        for (const Placement* q : there) b.pieces.push_back(here(*q));
    }
    for (const Fence& f : doc.fences)
        if (in_base(f)) {
            Fence g = f;
            for (FencePoint& q : g.points) q.x -= l.x, q.z -= l.z;
            b.fences.push_back(g);
        }
    for (const Patrol& p : doc.patrols)
        if (in_base(p)) {
            Patrol g = p;
            for (PatrolPoint& q : g.points) q.x -= l.x, q.z -= l.z;
            b.patrols.push_back(g);
        }
    return write_base(b);
}

void Edits::save_base(const std::string& folder) const {
    const std::string name = doc.base.name.empty() ? FIRST_BASE : doc.base.name;
    const std::string file = folder + "/bases/" + name + ".base";
    std::error_code gone;
    if (std::filesystem::exists(folder + "/base.base", gone)) {  // an older map's only base: it becomes bases/Base 1.base
        std::filesystem::create_directories(folder + "/bases", gone);
        if (!std::filesystem::exists(folder + "/bases/" + FIRST_BASE + ".base", gone))
            std::filesystem::rename(folder + "/base.base", folder + "/bases/" + FIRST_BASE + ".base", gone);
        std::filesystem::remove(folder + "/base.base", gone);
    }
    if (doc.base.on) {
        std::filesystem::create_directories(folder + "/bases", gone);
        std::ofstream(file, std::ios::binary) << base_text();
        std::ofstream(folder + "/bases/atual.txt", std::ios::binary) << name << "\n";  // the map opens with this one
    } else {
        std::filesystem::remove(file, gone);
    }
}

// base_new <name>: the lot empty again, as a new base (same lot, entries and border). base_name <name>: the base in use is called
// that from now on (its file: the editor's base_copy / base_rename, base_slots.cpp). Both undo.
EditResult Edits::base_slot_edit(const std::string& verb, std::istringstream& in) {
    if (!doc.base.on) return fail("este mapa nao tem base (base_lot)");
    std::string name;
    std::getline(in >> std::ws, name);
    if (const std::string why = base_name_problem(name); !why.empty()) return fail(verb + " <nome>: " + why);
    const Doc before = doc;
    doc.base.name = name;
    if (verb == "base_new") {
        std::vector<char> gone;  // decided before any goes (a building is where its first piece is)
        for (const Placement& p : doc.placed) gone.push_back(in_base(p));
        size_t i = 0;
        std::erase_if(doc.placed, [&](const Placement&) { return gone[i++]; });
        std::erase_if(doc.fences, [&](const Fence& f) { return in_base(f); });
        std::erase_if(doc.patrols, [&](const Patrol& p) { return in_base(p); });
    }
    EditResult r = changed_from(before);
    r.message = verb == "base_new" ? "base nova: " + name + " (lote vazio)" : "base agora se chama " + name;
    return r;
}

// base_lot <x> <z> <width> <depth> [south|north|east|west] | base_lot off
EditResult Edits::base_command(std::istringstream& in) {
    std::string first;
    in >> first;
    EditResult r;
    if (first == "off") {
        if (!doc.base.on) return fail("este mapa nao tem base");
        doc.base.on = false;
        return r.message = "o mapa nao tem mais base: tudo volta para o placed.lua", r;
    }
    std::istringstream again(first + " " + std::string(std::istreambuf_iterator<char>(in), {}));
    std::vector<double> v;
    double n;
    while (v.size() < 4 && again >> n) v.push_back(n);
    std::string edge = doc.base.edge, extra;
    if (v.size() == 4 && !(again >> edge)) edge = doc.base.edge;
    if (v.size() != 4 || !(v[2] > 0) || !(v[3] > 0) || (edge != "south" && edge != "north" && edge != "east" && edge != "west") || (again >> extra))
        return fail("base_lot <x> <z> <largura> <fundo> [south|north|east|west] ou base_lot off. Exemplo: base_lot 0 0 80 80 south");
    BaseLot& l = doc.base;
    l.on = true, l.x = v[0], l.y = 0, l.z = v[1], l.width = v[2], l.depth = v[3], l.edge = edge;
    int buildings = 0, pieces = 0;
    for (const Placement& p : doc.placed) pieces += in_base(p);
    for (const std::string& g : groups())
        if (const auto all = pieces_of(g); !all.empty() && in_base(*find(all.front()))) buildings++;
    const auto fences = std::count_if(doc.fences.begin(), doc.fences.end(), [&](const Fence& f) { return in_base(f); });
    const auto patrols = std::count_if(doc.patrols.begin(), doc.patrols.end(), [&](const Patrol& p) { return in_base(p); });
    r.message = "base no lote: " + std::to_string(buildings) + " grupos, " + std::to_string(pieces) + " pecas, " + std::to_string(fences) + " muros e fios, " +
                std::to_string(patrols) + " patrulhas (base.base)";
    return r;
}

EditResult Edits::base_point_command(const std::string& verb, std::istringstream& in) {
    if (!doc.base.on) return fail("este mapa nao tem base (base_lot)");
    const bool entry = verb.rfind("base_entry_", 0) == 0;
    std::vector<FencePoint>& points = entry ? doc.base.entries : doc.base.border;
    const std::string what = verb.substr(entry ? 11 : 12), name = entry ? "entrada" : "ponto da borda";
    EditResult r;
    std::vector<double> v;
    if (what == "clear" && !entry) {
        if (points.empty()) return fail("a base nao tem borda");
        points.clear();
        return r.message = "borda apagada: sair e se afastar como antes", r;
    }
    if (!numbers(in, -1, v)) v.clear();
    auto index = [&](double i) { return i >= 0 && i < double(points.size()) && i == std::floor(i); };
    if (what == "add" && (v.size() == 2 || (v.size() == 3 && !entry && (v[2] == -1 || index(v[2]))))) {
        const size_t at = v.size() == 3 ? size_t(v[2] + 1) : points.size();
        points.insert(points.begin() + long(at), {v[0], v[1]});
        r.message = name + " " + std::to_string(at + 1) + " em " + num(v[0]) + " " + num(v[1]);
        if (!entry && points.size() < 3) r.message += " (a borda vale com 3 pontos ou mais)";
    } else if (what == "move" && v.size() == 3 && index(v[0])) {
        points[size_t(v[0])] = {v[1], v[2]};
        r.message = name + " " + num(v[0] + 1) + " mudado";
    } else if (what == "erase" && v.size() == 1 && index(v[0])) {
        points.erase(points.begin() + long(v[0]));
        r.message = name + " " + num(v[0] + 1) + " apagado";
    } else {
        return fail("base_entry_add <x> <z> | base_entry_move <i> <x> <z> | base_entry_erase <i> | base_border_add <x> <z> [depois de i] | "
                    "base_border_move <i> <x> <z> | base_border_erase <i> | base_border_clear (i comeca em 0)");
    }
    return r;
}
