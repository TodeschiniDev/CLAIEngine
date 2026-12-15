// A road's file (game/roads/<name>.road): plain text, one line per thing.
#include "road.h"
#include <cstdio>
#include <sstream>

std::string road_path(const std::string& name) { return "roads/" + name + ".road"; }

std::string write_road(const Road& r) {
    std::string s = "-- estrada feita pelo editor (pontos por onde passa; alca so quando arrastada)\nkind " + r.kind + "\n";
    char b[160];
    std::snprintf(b, sizeof b, "width %.2f\n", r.width);
    s += b;
    if (r.closed) s += "closed\n";
    if (r.sidewalk >= 0) std::snprintf(b, sizeof b, "sidewalk %.2f\n", r.sidewalk), s += b;
    if (r.climb > 0) std::snprintf(b, sizeof b, "climb %.1f\n", r.climb), s += b;
    if (r.bank > 0) std::snprintf(b, sizeof b, "bank %.2f\n", r.bank), s += b;
    for (const RoadPoint& p : r.points) {
        if (p.manual) std::snprintf(b, sizeof b, "point %.2f %.2f %.2f %.2f\n", p.x, p.z, p.hx, p.hz);
        else std::snprintf(b, sizeof b, "point %.2f %.2f\n", p.x, p.z);
        s += b;
    }
    return s;
}

std::string read_road(const std::string& text, Road& out) {
    std::istringstream in(text);
    std::string line;
    out.points.clear(), out.closed = false, out.sidewalk = out.climb = out.bank = -1;
    while (std::getline(in, line)) {
        std::istringstream l(line);
        std::string word;
        if (!(l >> word) || word.rfind("--", 0) == 0) continue;
        if (word == "kind") {
            l >> out.kind;
        } else if (word == "width") {
            if (!(l >> out.width) || out.width <= 0) return "largura estranha: " + line;
        } else if (word == "sidewalk") {
            if (!(l >> out.sidewalk) || out.sidewalk < 0) return "calcada estranha: " + line;
        } else if (word == "climb") {
            if (!(l >> out.climb) || out.climb < 2 || out.climb > 25) return "subida estranha (2 a 25): " + line;
        } else if (word == "bank") {
            if (!(l >> out.bank) || out.bank < 0.5 || out.bank > 3) return "barranco estranho (0.5 a 3): " + line;
        } else if (word == "closed") {
            out.closed = true;
        } else if (word == "point") {
            RoadPoint p;
            if (!(l >> p.x >> p.z)) return "ponto sem x z: " + line;
            if (l >> p.hx >> p.hz) p.manual = true;
            out.points.push_back(p);
        } else {
            return "linha desconhecida: " + line;
        }
    }
    if (out.kind != "street" && out.kind != "highway" && out.kind != "dirt") return "tipo '" + out.kind + "' (street, highway, dirt)";
    return "";
}
