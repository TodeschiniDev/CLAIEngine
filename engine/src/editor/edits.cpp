#include "edits.h"
#include "edits_text.h"
#include "base_file.h"
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <sstream>

void Edits::load(const World& w) {
    doc.placed = w.placed, doc.adjustments = w.adjustments, doc.fences = w.fences, buildings = w.buildings, levels = w.building_levels, trades = w.trades, cable_rules = w.cables, wall_rules = w.walls;
    rules = w.terrain, rules.layer = nullptr, rules.roads = nullptr;
    doc.terrain = saved = w.terrain.layer ? w.terrain.layer->tiles : TerrainTiles{};
    doc.roads = saved_roads = w.roads;
    doc.patrols = w.patrols, doc.base = w.base;
    saved_patrols = map_patrols(w.patrols);
    past.clear(), future.clear();
}

const Placement* Edits::find(const std::string& name) const {
    for (const Placement& p : doc.placed)
        if (p.name == name) return &p;
    return nullptr;
}

Placement* Edits::find_mut(const std::string& name) {
    for (Placement& p : doc.placed)
        if (p.name == name) return &p;
    return nullptr;
}

std::string Edits::next_name() const {  // placed_N with N above every number in use: names never repeat
    int top = 0;
    for (const Placement& p : doc.placed)
        if (p.name.rfind("placed_", 0) == 0) top = std::max(top, std::atoi(p.name.c_str() + 7));
    return "placed_" + std::to_string(top + 1);
}

EditResult Edits::changed_from(const Doc& before) const {
    EditResult r;
    r.objects = doc.placed != before.placed;
    r.restart = doc.adjustments != before.adjustments;  // an archetype number goes back: read the level again
    r.terrain = changed_chunks(doc.terrain, before.terrain);
    r.roads = doc.roads != before.roads;
    r.patrols = doc.patrols != before.patrols;
    r.fences = doc.fences != before.fences;
    return r;
}

EditResult Edits::run(const std::string& command) {
    std::istringstream in(command);
    std::string verb;
    in >> verb;
    if (verb == "undo" || verb == "redo") {
        auto& from = verb == "undo" ? past : future;
        auto& to = verb == "undo" ? future : past;
        if (from.empty()) return fail(verb == "undo" ? "nada para desfazer" : "nada para refazer");
        to.push_back(doc);
        doc = from.back();
        from.pop_back();
        EditResult r = changed_from(to.back());
        r.message = verb == "undo" ? "desfeito" : "refeito";
        return r;
    }
    const Doc before = doc;
    EditResult r;
    std::vector<double> v;
    // Collision box: 1 number (a cube) or 3 (half sides x, y, z). None: kept.
    auto box = [&](Placement& p) {
        v.clear();
        if (!numbers(in, -1, v)) return true;
        if (v.size() != 1 && v.size() != 3) return false;
        for (int i = 0; i < 3; i++) p.box[i] = v[v.size() == 1 ? 0 : size_t(i)];
        return std::all_of(p.box, p.box + 3, [](double h) { return h > 0; });
    };
    if (verb.rfind("road_", 0) == 0) {
        r = road_command(verb, in);
        if (!r.ok) return r;
    } else if (verb.rfind("patrol_", 0) == 0) {
        r = patrol_command(verb, in);
        if (!r.ok) return r;
    } else if (verb.rfind("fence_", 0) == 0 || verb == "cable" || verb == "cable_all" || verb == "cable_branch") {
        r = verb.rfind("fence_", 0) == 0 ? fence_command(verb, in) : cable_command(verb, in);
        if (!r.ok) return r;
        if (const std::string why = cable_problem(before.fences, before.placed); !why.empty()) return doc.fences = before.fences, fail(why);
        if (const std::string why = wall_problem(before.fences, before.placed); !why.empty()) return doc.fences = before.fences, fail(why);
    } else if (verb == "paint" || verb == "paint_inside") {
        r = paint_command(verb, in);
        if (!r.ok) return r;
    } else if (verb == "base_lot" || verb == "base_new" || verb == "base_name" || verb.rfind("base_entry_", 0) == 0 || verb.rfind("base_border_", 0) == 0) {
        r = verb == "base_lot" ? base_command(in) : verb == "base_new" || verb == "base_name" ? base_slot_edit(verb, in) : base_point_command(verb, in);
        if (!r.ok) return r;
    } else if (verb == "renew") {
        r = renew_command(in);
        if (!r.ok || !r.objects) return r;
    } else if (verb == "shift" || verb == "spin" || verb == "copy_set" || verb == "delete_set" || verb == "group" || verb == "ungroup" || verb == "level_set") {
        r = set_command(verb, in);
        if (!r.ok) return r;
    } else if (verb == "sculpt" || verb == "sculpt+") {
        std::string mode;
        in >> mode;
        if (!rules.enabled) return fail("esta fase nao tem terreno (terrain{})");
        if (!numbers(in, -1, v) || v.size() < 4 || v.size() > 5)
            return fail("sculpt <raise|lower|smooth|flatten|clear|grow> <x> <z> <raio> <forca> [altura]. Exemplo: sculpt raise 10 5 4 0.2");
        std::string problem;
        r.terrain = sculpt(doc.terrain, rules, mode, v[0], v[1], v[2], v[3], v.size() == 5 ? v[4] : 0, version, problem);
        if (!problem.empty()) return fail(problem);
        r.message = "terreno: " + std::to_string(r.terrain.size()) + " pedacos mudados";
        if (verb == "sculpt+" && !past.empty()) return r;  // same stroke: the undo step before it covers it
    } else if (verb == "trade_blocks") {
        const int n = tradable();
        if (!n) return fail("nao ha blocos com modelo para trocar");
        for (const Trade& t : trades) {
            size_t turn = 0;
            for (Placement& p : doc.placed)
                if (p.archetype == t.from) p.archetype = t.to[turn++ % t.to.size()], p.y += t.lift, p.paint.fill(-1);
            std::erase_if(doc.placed, [&](const Placement& p) { return std::find(t.drop.begin(), t.drop.end(), p.archetype) != t.drop.end(); });
        }
        r.objects = true, r.message = std::to_string(n) + " blocos trocados por modelos (Ctrl+Z desfaz)";
    } else if (verb == "place") {
        Placement p;
        if (!(in >> p.archetype) || !numbers(in, 3, v))
            return fail("place <arquetipo> <x> <y> <z> [giro] [caixa: 1 ou 3 numeros]. Exemplo: place rock 10 0 5");
        p.x = v[0], p.y = v[1], p.z = v[2];
        double yaw;
        if (in >> yaw) p.yaw = yaw;
        if (p.archetype.rfind("building/", 0) == 0) {
            const std::string name = p.archetype.substr(9);
            auto b = buildings.find(name);
            if (b == buildings.end()) return fail("predio pronto '" + name + "' nao existe (building{} da fase)");
            std::string group = name;
            for (int i = 2; !pieces_of(group).empty(); i++) group = name + " " + std::to_string(i);
            for (Placement q : building_pieces(b->second, name, p.x, p.y, p.z, p.yaw, group))
                q.name = next_name(), r.set.push_back(q.name), doc.placed.push_back(q);
            if (const std::string why = wall_problem(before.fences, before.placed); !why.empty()) return doc = before, fail(why);
            follow_cables(verb, before);
            past.push_back(before), future.clear();
            return r.objects = true, r.fences = doc.fences != before.fences, r.message = group + " colocado", r;
        }
        if (!box(p)) return fail("caixa: 1 numero (cubo) ou 3 (metades x y z), maiores que zero");
        p.name = next_name(), join(p);
        doc.placed.push_back(p);
        r.objects = true, r.placed = p.name, r.message = p.name + " colocado" + (p.group.empty() ? "" : " em " + p.group);
    } else if (verb == "move" || verb == "turn" || verb == "resize" || verb == "delete" || verb == "copy") {
        std::string name;
        in >> name;
        Placement* p = find_mut(name);
        if (!p) return fail("objeto '" + name + "' nao foi colocado pelo editor");
        if (verb == "delete") {
            doc.placed.erase(doc.placed.begin() + (p - doc.placed.data()));
        } else if (verb == "copy") {  // moved by dx dz (the editor's grid), or beside the original along x
            Placement c = *p;
            if (numbers(in, 2, v)) c.x += v[0], c.z += v[1];
            else c.x += 2 * c.box[0] + 0.5;
            c.name = next_name();
            doc.placed.push_back(c);
            r.placed = c.name;
        } else if (verb == "move") {
            if (!numbers(in, 3, v)) return fail("move <nome> <x> <y> <z>");
            p->x = v[0], p->y = v[1], p->z = v[2], join(*p);
        } else if (verb == "turn") {
            if (!numbers(in, 1, v)) return fail("turn <nome> <graus>");
            p->yaw = v[0];
        } else {
            const Placement old = *p;
            if (!box(*p) || v.empty()) {
                *p = old;
                return fail("resize <nome> <caixa: 1 numero (cubo) ou 3 (metades x y z), maiores que zero>");
            }
        }
        r.objects = true;
        r.message = verb == "copy" ? r.placed + " copiado de " + name : name + (verb == "delete" ? " apagado" : " mudado");
    } else if (verb == "adjust") {
        Adjustment a;
        if (!(in >> a.archetype >> a.field) || !numbers(in, -1, a.values))
            return fail("adjust <arquetipo> <campo> <numeros>. Exemplo: adjust hero hold.support_at 0 0.03 0.35");
        Archetype probe;  // checks the field and the count without touching the world
        if (std::string e = adjust_archetype(probe, a.field, a.values); !e.empty()) return fail(e);
        bool replaced = false;
        for (Adjustment& old : doc.adjustments)
            if (old.archetype == a.archetype && old.field == a.field) old = a, replaced = true;
        if (!replaced) doc.adjustments.push_back(a);
        r.archetype = a.archetype, r.field = a.field, r.values = a.values;
        r.message = a.archetype + "." + a.field + " ajustado";
    } else {
        return fail("comando '" + verb + "' nao existe (place, move, turn, resize, copy, delete, shift, spin, copy_set, delete_set, renew, group, ungroup, level_set, paint, paint_inside, adjust, sculpt, road_..., patrol_..., fence_..., cable, cable_all, undo, redo)");
    }
    if (r.objects)
        if (const std::string why = wall_problem(before.fences, before.placed); !why.empty()) return doc = before, fail(why);
    if (r.objects) follow_cables(verb, before);
    r.fences = r.fences || doc.fences != before.fences;
    past.push_back(before);
    future.clear();
    return r;
}

void Edits::rest(const std::string& name, double y) {
    if (Placement* p = find_mut(name)) p->y = std::round(y * 1000) / 1000;
}

int Edits::tradable() const {
    int n = 0;
    for (const Trade& t : trades)
        for (const Placement& p : doc.placed) n += p.archetype == t.from;
    return n;
}

const Road* Edits::road(const std::string& name) const {
    for (const Road& r : doc.roads)
        if (r.name == name) return &r;
    return nullptr;
}

std::shared_ptr<const TerrainLayer> Edits::layer() const {
    if (doc.terrain.empty()) return nullptr;
    auto l = std::make_shared<TerrainLayer>();
    l->points = rules.samples - 1;
    l->tiles = doc.terrain;
    return l;
}

void Edits::save_terrain(const std::string& folder) {
    for (const TileKey& k : changed_chunks(saved, doc.terrain)) {  // the tile and the 3 before it: check each
        auto now = doc.terrain.find(k), was = saved.find(k);
        if (now == doc.terrain.end() && was == saved.end()) continue;
        if (now != doc.terrain.end() && was != saved.end() && now->second == was->second) continue;
        const std::filesystem::path file = std::filesystem::path(folder) / tile_path(k);
        std::error_code e;
        if (now == doc.terrain.end()) {
            std::filesystem::remove(file, e);
        } else {
            std::filesystem::create_directories(file.parent_path(), e);
            std::ofstream(file, std::ios::binary) << write_tile(*now->second, rules.samples - 1);
        }
    }
    saved = doc.terrain;
}

std::string Edits::to_lua() const {
    std::string s =
        "-- Escrito pelo editor (Tab no jogo). Pode mudar a mao; o editor reescreve tudo ao mudar algo.\n"
        "-- place{}: objeto parado (modelo do arquetipo). adjust{}: numero de um arquetipo (vale sobre o level.lua).\n";
    auto paint = [](const Placement& p) {
        std::string t;
        for (int c : p.paint) {
            char b[16] = "-";
            if (c >= 0) std::snprintf(b, sizeof b, "%06x", c);
            t += (t.empty() ? "" : " ") + std::string(b);
        }
        return t == "- - - - - -" ? "" : ", paint = \"" + t + "\"";
    };
    for (const Placement& p : doc.placed)
        if (!in_base(p)) s += "place { name = \"" + p.name + "\", archetype = \"" + p.archetype + "\", x = " + num(p.x) + ", y = " +
             num(p.y) + ", z = " + num(p.z) + ", yaw = " + num(p.yaw) + ", box = { " + num(p.box[0]) + ", " +
             num(p.box[1]) + ", " + num(p.box[2]) + " }" + (p.group.empty() ? "" : ", group = \"" + p.group + "\"") + paint(p) + (p.spot.empty() ? "" : ", spot = \"" + p.spot + "\"") + " }\n";
    s += fences_lua();
    for (const Adjustment& a : doc.adjustments) {
        s += "adjust { \"" + a.archetype + "\", \"" + a.field + "\"";
        for (double x : a.values) s += ", " + num(x);
        s += " }\n";
    }
    return s;
}
