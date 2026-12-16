// Commands on several pieces at once, and buildings (pieces with the same 'group'): moved, turned, copied and
// deleted whole. The soldiers' points inside a building go with it.
#include "edits.h"
#include "edits_text.h"
#include <algorithm>
#include <map>

namespace {

const double SINK = 0.06;  // a floor's top is this far above the ground around it

std::string as_word(std::string name) {  // a name with spaces, as one word of a command
    std::replace(name.begin(), name.end(), ' ', '_');
    return "@" + name;
}

// Floors and roofs: what says where the inside of a building is (walls, trees and props do not).
bool slab(const Placement& p) { return p.box[0] >= 0.9 && p.box[2] >= 0.9 && p.box[1] <= 0.5; }

bool over(const Placement& p, double x, double z) {
    const double a = p.yaw * 3.14159265358979323846 / 180, c = std::cos(a), s = std::sin(a), dx = x - p.x, dz = z - p.z;
    return std::fabs(c * dx - s * dz) <= p.box[0] && std::fabs(s * dx + c * dz) <= p.box[2];
}

void turn_about(double degrees, double cx, double cz, double& x, double& z) {  // the same way as a piece's yaw
    const double a = degrees * 3.14159265358979323846 / 180, c = std::cos(a), s = std::sin(a), dx = x - cx, dz = z - cz;
    x = cx + c * dx + s * dz, z = cz - s * dx + c * dz;
}

}  // namespace

std::vector<std::string> Edits::pieces_of(const std::string& group) const {
    std::vector<std::string> names;
    for (const Placement& p : doc.placed)
        if (!group.empty() && p.group == group) names.push_back(p.name);
    return names;
}

std::vector<std::string> Edits::groups() const {
    std::vector<std::string> all;
    for (const Placement& p : doc.placed)
        if (!p.group.empty() && std::find(all.begin(), all.end(), p.group) == all.end()) all.push_back(p.group);
    return all;
}

std::string Edits::set_text(const std::vector<std::string>& names) const {
    const Placement* first = names.empty() ? nullptr : find(names[0]);
    if (first && !first->group.empty() && pieces_of(first->group).size() == names.size() &&
        std::all_of(names.begin(), names.end(), [&](const std::string& n) { const Placement* p = find(n); return p && p->group == first->group; }))
        return as_word(first->group);
    if (names.size() > 1 && names.size() == doc.placed.size()) return "*";  // everything: not hundreds of names
    std::string s;
    for (const std::string& n : names) s += (s.empty() ? "" : ",") + n;
    return s;
}

Edits::Bounds Edits::bounds(const std::vector<std::string>& names) const {
    Bounds b;
    for (const std::string& n : names) {
        const Placement* p = find(n);
        if (!p) continue;
        const double a = p->yaw * 3.14159265358979323846 / 180, c = std::fabs(std::cos(a)), s = std::fabs(std::sin(a));
        const double hx = c * p->box[0] + s * p->box[2], hz = s * p->box[0] + c * p->box[2];
        b.x0 = std::min(b.x0, p->x - hx), b.x1 = std::max(b.x1, p->x + hx), b.z0 = std::min(b.z0, p->z - hz), b.z1 = std::max(b.z1, p->z + hz);
        b.y0 = std::min(b.y0, p->y), b.y1 = std::max(b.y1, p->y + 2 * p->box[1]);
    }
    return b;
}

void Edits::join(Placement& p) const {
    if (!p.group.empty()) return;
    for (const Placement& q : doc.placed) {
        if (q.group.empty() || q.name == p.name || !slab(q) || !over(q, p.x, p.z)) continue;
        const Bounds b = bounds(pieces_of(q.group));
        if (p.y >= b.y0 - 0.2 && p.y <= b.y1 + 0.3) return void(p.group = q.group);
    }
}

EditResult Edits::replace(const World& w) {
    const Doc before = doc;
    doc.placed = w.placed, doc.adjustments = w.adjustments, doc.roads = w.roads, doc.patrols = w.patrols, doc.fences = w.fences;
    doc.terrain.clear();
    if (w.terrain.layer)
        for (const auto& [k, t] : w.terrain.layer->tiles) {  // equal ones stay the same tile: nothing to draw again
            auto was = before.terrain.find(k);
            if (was != before.terrain.end() && was->second->cm == t->cm && was->second->firm == t->firm && was->second->bare == t->bare) {
                doc.terrain[k] = was->second;
                continue;
            }
            auto mine = std::make_shared<TerrainTile>(*t);
            mine->version = ++version, doc.terrain[k] = mine;
        }
    past.push_back(before), future.clear();
    return changed_from(before);
}

EditResult Edits::set_command(const std::string& verb, std::istringstream& in) {
    EditResult r;
    std::string word, whole;  // whole: the set is this building
    in >> word;
    std::vector<std::string>& names = r.set;
    if (word[0] == '@') {
        for (const std::string& g : groups())
            if (as_word(g) == word) whole = g;
        names = pieces_of(whole);
        if (names.empty()) return fail("nao ha predio " + word);
    } else if (word == "*") {
        for (const Placement& p : doc.placed) names.push_back(p.name);
        if (names.empty()) return fail("nao ha pecas no mapa");
    } else {
        std::istringstream list(word);
        for (std::string n; std::getline(list, n, ',');) {
            if (!find(n)) return fail("objeto '" + n + "' nao foi colocado pelo editor");
            names.push_back(n);
        }
        if (names.empty()) return fail(verb + " <nomes com virgula, @Predio ou *> ...");
        if (const std::string t = set_text(names); t[0] == '@') whole = find(names[0])->group;
    }
    std::vector<double> v;
    const Bounds b = bounds(names);
    const std::string what = whole.empty() ? std::to_string(names.size()) + " pecas" : whole;
    auto each = [&](auto&& change) {
        for (const std::string& n : names) change(*find_mut(n));
    };
    std::map<std::string, size_t> full;  // the buildings that are in the set with all their pieces
    for (const std::string& n : names)
        if (const std::string& g = find(n)->group; !g.empty()) full[g]++;
    std::erase_if(full, [&](const auto& g) { return pieces_of(g.first).size() != g.second; });
    // The soldiers' points inside those buildings, before they move (everything moves: all the points).
    std::vector<PatrolPoint*> walkers;
    if (verb == "shift" || verb == "spin") {
        std::vector<const Placement*> floors;
        for (const std::string& n : names)
            if (const Placement* p = find(n); slab(*p) && full.count(p->group)) floors.push_back(p);
        for (Patrol& route : doc.patrols)
            for (PatrolPoint& at : route.points)
                if (names.size() == doc.placed.size() || std::any_of(floors.begin(), floors.end(), [&](const Placement* p) { return over(*p, at.x, at.z); }))
                    walkers.push_back(&at);
    }
    r.objects = true;
    if (verb == "shift") {
        if (!numbers(in, 3, v)) return fail("shift <pecas> <dx> <dy> <dz>");
        each([&](Placement& p) { p.x += v[0], p.y += v[1], p.z += v[2]; });
        for (PatrolPoint* at : walkers) at->x += v[0], at->z += v[2];
        r.message = what + " movido";
    } else if (verb == "spin") {
        if (!numbers(in, -1, v) || (v.size() != 1 && v.size() != 3)) return fail("spin <pecas> <graus> [x z]");
        const double cx = v.size() == 3 ? v[1] : (b.x0 + b.x1) / 2, cz = v.size() == 3 ? v[2] : (b.z0 + b.z1) / 2;
        each([&](Placement& p) { turn_about(v[0], cx, cz, p.x, p.z), p.yaw = std::fmod(p.yaw + v[0] + 720, 360); });
        for (PatrolPoint* at : walkers) turn_about(v[0], cx, cz, at->x, at->z);
        r.message = what + " girado";
    } else if (verb == "copy_set") {
        if (!numbers(in, 3, v)) return fail("copy_set <pecas> <dx> <dy> <dz>");
        std::map<std::string, std::string> twins;  // "Torre" -> "Torre 2", "Torre 2" -> "Torre 3"
        for (const auto& [group, count] : full) {
            const std::string stem = group.substr(0, group.find_last_not_of("0123456789 ") + 1);
            auto taken = [&](const std::string& name) {
                return !pieces_of(name).empty() || std::any_of(twins.begin(), twins.end(), [&](const auto& t) { return t.second == name; });
            };
            std::string twin = group;
            for (int i = 2; taken(twin); i++) twin = stem + " " + std::to_string(i);
            twins[group] = twin;
        }
        std::vector<std::string> made;
        for (const std::string& n : names) {
            Placement p = *find(n);
            p.x += v[0], p.y += v[1], p.z += v[2], p.name = next_name();
            if (auto t = twins.find(p.group); t != twins.end()) p.group = t->second;
            made.push_back(p.name), doc.placed.push_back(p);
        }
        names = made, r.message = what + " copiado";
    } else if (verb == "delete_set") {
        std::erase_if(doc.placed, [&](const Placement& p) { return std::find(names.begin(), names.end(), p.name) != names.end(); });
        names.clear(), r.message = what + " apagado";
    } else if (verb == "group") {
        std::string name;
        std::getline(in >> std::ws, name);
        for (char& c : name)
            if (c == '"' || c == '\\' || c == '_' || c == ',' || c == '@' || (unsigned char)c < 32) c = ' ';
        name.erase(name.find_last_not_of(' ') + 1), name.erase(0, name.find_first_not_of(' '));
        if (name.empty()) return fail("group <pecas> <nome do predio>. Exemplo: group placed_3,placed_4 Torre");
        if (!whole.empty() && name != whole && !pieces_of(name).empty()) return fail("ja existe um predio chamado " + name);
        each([&](Placement& p) { p.group = name; });
        names = pieces_of(name), r.message = name + ": " + std::to_string(names.size()) + " pecas";
    } else if (verb == "ungroup") {
        each([&](Placement& p) { p.group.clear(); });
        r.message = what + ": pecas soltas";
    } else {  // level_set
        if (!rules.enabled) return fail("esta fase nao tem terreno (terrain{})");
        std::vector<GroundBox> boxes;
        const Placement* floor = nullptr;  // the lowest one: the ground goes just under its top
        for (const std::string& n : names) {
            const Placement* p = find(n);
            boxes.push_back({p->x, p->z, p->yaw * 3.14159265358979323846 / 180, p->box[0], p->box[2]});
            if (slab(*p) && p->y < b.y0 + 0.5 && (!floor || p->y < floor->y)) floor = p;
        }
        r.objects = false;
        r.terrain = level_ground(doc.terrain, rules, boxes, floor ? floor->y + 2 * floor->box[1] - SINK : b.y0, 1.5, 2, version);
        r.message = "chao aplainado embaixo de " + what;
    }
    r.patrols = !walkers.empty();
    return r;
}
