#include "edits.h"
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace {

EditResult fail(const std::string& why) {
    EditResult r;
    r.ok = false, r.message = "erro: " + why;
    return r;
}

// Up to 3 decimals, no trailing zeros ("0.35", "10", "-2.125").
std::string num(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", std::fabs(v) < 0.0005 ? 0.0 : v);
    std::string s = b;
    while (s.back() == '0') s.pop_back();
    if (s.back() == '.') s.pop_back();
    return s;
}

// Reads 'count' numbers (count < 0: all that are left). False if missing or not numbers.
bool numbers(std::istringstream& in, int count, std::vector<double>& out) {
    double v;
    while ((count < 0 || int(out.size()) < count) && in >> v) out.push_back(v);
    if (count < 0) return !out.empty() && in.eof();
    return int(out.size()) == count;
}

}  // namespace

void Edits::load(const World& w) {
    doc.placed = w.placed, doc.adjustments = w.adjustments;
    rules = w.terrain, rules.layer = nullptr;
    doc.terrain = saved = w.terrain.layer ? w.terrain.layer->tiles : TerrainTiles{};
    doc.roads = saved_roads = w.roads;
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
        EditResult r;
        r.objects = doc.placed != to.back().placed;
        r.restart = doc.adjustments != to.back().adjustments;  // an archetype number goes back: read the level again
        r.terrain = changed_chunks(doc.terrain, to.back().terrain);
        r.roads = doc.roads != to.back().roads;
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
    } else if (verb == "sculpt" || verb == "sculpt+") {
        std::string mode;
        in >> mode;
        if (!rules.enabled) return fail("esta fase nao tem terreno (terrain{})");
        if (!numbers(in, -1, v) || v.size() < 4 || v.size() > 5)
            return fail("sculpt <raise|lower|smooth|flatten> <x> <z> <raio> <forca> [altura]. Exemplo: sculpt raise 10 5 4 0.2");
        std::string problem;
        r.terrain = sculpt(doc.terrain, rules, mode, v[0], v[1], v[2], v[3], v.size() == 5 ? v[4] : 0, version, problem);
        if (!problem.empty()) return fail(problem);
        r.message = "terreno: " + std::to_string(r.terrain.size()) + " pedacos mudados";
        if (verb == "sculpt+" && !past.empty()) return r;  // same stroke: the undo step before it covers it
    } else if (verb == "place") {
        Placement p;
        if (!(in >> p.archetype) || !numbers(in, 3, v))
            return fail("place <arquetipo> <x> <y> <z> [giro] [caixa: 1 ou 3 numeros]. Exemplo: place rock 10 0 5");
        p.x = v[0], p.y = v[1], p.z = v[2];
        double yaw;
        if (in >> yaw) p.yaw = yaw;
        if (!box(p)) return fail("caixa: 1 numero (cubo) ou 3 (metades x y z), maiores que zero");
        p.name = next_name();
        doc.placed.push_back(p);
        r.objects = true, r.placed = p.name, r.message = p.name + " colocado";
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
            p->x = v[0], p->y = v[1], p->z = v[2];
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
        return fail("comando '" + verb + "' nao existe (place, move, turn, resize, copy, delete, adjust, sculpt, road_..., undo, redo)");
    }
    past.push_back(before);
    future.clear();
    return r;
}

const Road* Edits::road(const std::string& name) const {
    for (const Road& r : doc.roads)
        if (r.name == name) return &r;
    return nullptr;
}

EditResult Edits::road_command(const std::string& verb, std::istringstream& in) {
    EditResult r;
    std::vector<double> v;
    std::string name, kind;
    if (verb == "road_new") {
        Road road;
        if (!(in >> road.kind) || !numbers(in, 3, v) || v[0] <= 0)
            return fail("road_new <street|highway|dirt> <largura> <x> <z>. Exemplo: road_new street 8 10 5");
        if (road.kind != "street" && road.kind != "highway" && road.kind != "dirt") return fail("tipo: street, highway ou dirt");
        int top = 0;
        for (const Road& o : doc.roads) top = std::max(top, std::atoi(o.name.c_str() + 5));
        char b[32];
        std::snprintf(b, sizeof b, "road_%03d", top + 1);  // in name order = the order they are built in
        road.name = b, road.width = v[0], road.points.push_back({v[1], v[2]});
        doc.roads.push_back(road);
        r.road = road.name, r.road_point = 0;
    } else {
        if (!(in >> name)) return fail(verb + " <estrada> ...");
        auto it = std::find_if(doc.roads.begin(), doc.roads.end(), [&](const Road& o) { return o.name == name; });
        if (it == doc.roads.end()) return fail("estrada '" + name + "' nao existe");
        Road& road = *it;
        auto point = [&](int i) { return i >= 0 && i < int(road.points.size()); };
        r.road = name;
        if (verb == "road_add" && numbers(in, 2, v)) {
            road.points.push_back({v[0], v[1]}), r.road_point = int(road.points.size()) - 1;
        } else if (verb == "road_move" && numbers(in, 3, v) && point(int(v[0]))) {
            road.points[size_t(v[0])].x = v[1], road.points[size_t(v[0])].z = v[2], r.road_point = int(v[0]);
        } else if (verb == "road_handle" && numbers(in, 1, v) && point(int(v[0]))) {
            RoadPoint& p = road.points[size_t(v[0])];
            std::string word;
            r.road_point = int(v[0]);
            if (in >> word && word == "auto") p.manual = false, p.hx = p.hz = 0;
            else if (double hz; !word.empty() && (in >> hz)) p.manual = true, p.hx = std::atof(word.c_str()), p.hz = hz;
            else return fail("road_handle <estrada> <ponto> <hx> <hz> | auto");
        } else if (verb == "road_erase" && numbers(in, 1, v) && point(int(v[0]))) {
            road.points.erase(road.points.begin() + long(v[0]));
            r.road_point = std::min(int(v[0]), int(road.points.size()) - 1);
        } else if (verb == "road_delete") {
            doc.roads.erase(it), r.road.clear();
        } else if (verb == "road_set" && (in >> kind) && numbers(in, 1, v) && v[0] > 0 &&
                   (kind == "street" || kind == "highway" || kind == "dirt")) {
            road.kind = kind, road.width = v[0];
        } else {
            return fail("estrada: road_new, road_add, road_move, road_handle, road_erase, road_delete, road_set (numeros ou ponto errados)");
        }
    }
    r.roads = true;
    r.message = r.road.empty() ? "estrada apagada" : r.road + " mudada";
    return r;
}

void Edits::save_roads(const std::string& folder) {
    std::error_code e;
    for (const Road& old : saved_roads)
        if (!road(old.name)) std::filesystem::remove(std::filesystem::path(folder) / road_path(old.name), e);
    for (const Road& now : doc.roads) {
        auto was = std::find_if(saved_roads.begin(), saved_roads.end(), [&](const Road& o) { return o.name == now.name; });
        if (was != saved_roads.end() && *was == now) continue;
        const std::filesystem::path file = std::filesystem::path(folder) / road_path(now.name);
        std::filesystem::create_directories(file.parent_path(), e);
        std::ofstream(file, std::ios::binary) << write_road(now);
    }
    saved_roads = doc.roads;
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
    for (const Placement& p : doc.placed)
        s += "place { name = \"" + p.name + "\", archetype = \"" + p.archetype + "\", x = " + num(p.x) + ", y = " +
             num(p.y) + ", z = " + num(p.z) + ", yaw = " + num(p.yaw) + ", box = { " + num(p.box[0]) + ", " +
             num(p.box[1]) + ", " + num(p.box[2]) + " } }\n";
    for (const Adjustment& a : doc.adjustments) {
        s += "adjust { \"" + a.archetype + "\", \"" + a.field + "\"";
        for (double x : a.values) s += ", " + num(x);
        s += " }\n";
    }
    return s;
}
