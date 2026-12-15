// The road commands of the editor (road_new, road_add, ...) and writing the road files.
#include "edits.h"
#include "edits_text.h"
#include "road_roundabout.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

EditResult Edits::road_command(const std::string& verb, std::istringstream& in) {
    EditResult r;
    std::vector<double> v;
    std::string name, kind;
    int top = 0;
    for (const Road& o : doc.roads) top = std::max(top, std::atoi(o.name.c_str() + 5));
    if (verb == "road_roundabout") {  // balão: a ring there, the roads that passed inside cut at it
        if (!numbers(in, 3, v) || v[2] < 6) return fail("road_roundabout <x> <z> <raio, 6 ou mais>. Exemplo: road_roundabout 10 5 16");
        int next = top + 1;
        if (!make_roundabout(doc.roads, v[0], v[1], v[2], next, r.road)) return fail("nenhuma estrada passa ali: o balão vai num cruzamento");
        r.road_point = 0;
    } else if (verb == "road_ring") {  // a balão's new radius: the ring and the ends touching it move
        if (!(in >> name) || !numbers(in, 1, v) || v[0] < 6) return fail("road_ring <anel> <raio, 6 ou mais>");
        if (!resize_roundabout(doc.roads, name, v[0])) return fail("'" + name + "' nao e o anel de um balao");
        r.road = name, r.road_point = 0;
    } else if (verb == "road_new") {
        Road road;
        if (!(in >> road.kind) || !numbers(in, 3, v) || v[0] <= 0)
            return fail("road_new <street|highway|dirt> <largura> <x> <z>. Exemplo: road_new street 8 10 5");
        if (road.kind != "street" && road.kind != "highway" && road.kind != "dirt") return fail("tipo: street, highway ou dirt");
        char b[32];
        std::snprintf(b, sizeof b, "road_%03d", top + 1);  // in name order = the order they are built in
        road.name = b, road.width = v[0], road.climb = road_climb_of(road.kind), road.points.push_back({v[1], v[2]});
        doc.roads.push_back(road);
        r.road = road.name, r.road_point = 0;
    } else {
        if (!(in >> name)) return fail(verb + " <estrada> ...");
        auto it = std::find_if(doc.roads.begin(), doc.roads.end(), [&](const Road& o) { return o.name == name; });
        if (it == doc.roads.end()) return fail("estrada '" + name + "' nao existe");
        Road& road = *it;
        auto point = [&](int i) { return i >= 0 && i < int(road.points.size()); };
        r.road = name;
        std::string word;
        if (verb == "road_add" && numbers(in, 2, v)) {  // at the end, or "start": before the first point
            if (in >> word && word == "start") road.points.insert(road.points.begin(), RoadPoint{v[0], v[1]}), r.road_point = 0;
            else road.points.push_back({v[0], v[1]}), r.road_point = int(road.points.size()) - 1;
        } else if (verb == "road_insert" && numbers(in, 3, v) && v[0] >= 1 && v[0] <= double(road.points.size())) {
            road.points.insert(road.points.begin() + long(v[0]), RoadPoint{v[1], v[2]}), r.road_point = int(v[0]);
        } else if (verb == "road_sidewalk" && numbers(in, 1, v) && v[0] >= 0 && v[0] <= 2.5) {  // wider than the corners' 3 m: it would fold
            road.sidewalk = v[0];
        } else if (verb == "road_climb" && numbers(in, 1, v) && v[0] >= 2 && v[0] <= 25) {
            road.climb = std::round(v[0] * 10) / 10;
        } else if (verb == "road_bank" && numbers(in, 1, v) && v[0] >= 0.5 && v[0] <= 3) {
            road.bank = std::round(v[0] * 100) / 100;
        } else if (verb == "road_close" && (in >> word) && (word == "on" || word == "off")) {
            if (word == "on" && road.points.size() < 3) return fail("para fechar, a estrada precisa de 3 pontos ou mais");
            road.closed = word == "on";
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
            if (road.climb == road_climb_of(road.kind)) road.climb = road_climb_of(kind);  // still the kind's own
            road.kind = kind, road.width = v[0];
        } else {
            return fail("estrada: road_new, road_add [start], road_insert <antes de> x z, road_move, road_handle, road_erase, road_delete, road_set, road_close on|off, road_roundabout x z raio, road_ring anel raio, road_sidewalk estrada largura 0 a 2.5, road_climb estrada % 2 a 25, road_bank estrada 0.5 a 3 (numeros ou ponto errados)");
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

