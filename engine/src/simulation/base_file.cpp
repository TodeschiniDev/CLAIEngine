// The base file: written and read here, strictly (base_file.h).
#include "base_file.h"
#include "editing.h"
#include "fence.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace {

std::string num(double v) {  // up to 3 decimals, no trailing zeros (as the editor writes)
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", std::fabs(v) < 0.0005 ? 0.0 : v);
    std::string s = b;
    while (s.back() == '0') s.pop_back();
    if (s.back() == '.') s.pop_back();
    return s;
}

bool word_ok(const std::string& w) { return !w.empty() && w.find_first_of(" \t") == std::string::npos; }

void turn_about(double degrees, double& x, double& z) {  // the same way as a piece's yaw (edits_text.h)
    const double a = degrees * 3.14159265358979323846 / 180, c = std::cos(a), s = std::sin(a), dx = x, dz = z;
    x = c * dx + s * dz, z = -s * dx + c * dz;
}

std::string fence_line(const Fence& f) {
    std::string s = "fence " + f.kind + " " + num(f.height) + (f.closed ? " closed" : " open");
    for (const FencePoint& p : f.points) s += " " + num(p.x) + " " + num(p.z);
    if (!f.gaps.empty()) {
        s += " gaps";
        for (const FenceGap& g : f.gaps) s += " " + std::to_string(g.stretch) + " " + num(g.along) + " " + num(g.width);
        std::string gates;
        for (size_t i = 0; i < f.gaps.size(); i++)
            if (f.gaps[i].gate) gates += " " + std::to_string(i);
        if (!gates.empty()) s += " gates" + gates;
    }
    return s + "\n";
}

std::string piece_line(const Placement& p) {
    std::string s = "piece " + p.archetype + " " + num(p.x) + " " + num(p.y) + " " + num(p.z) + " " + num(p.yaw) + " " + num(p.box[0]) + " " +
                    num(p.box[1]) + " " + num(p.box[2]);
    if (std::any_of(p.paint.begin(), p.paint.end(), [](int c) { return c >= 0; })) {
        s += " paint";
        for (int c : p.paint) {
            char b[16] = "-";
            if (c >= 0) std::snprintf(b, sizeof b, "%06x", c);
            s += " " + std::string(b);
        }
    }
    if (!p.spot.empty()) s += " spot " + p.spot;
    if (!p.group.empty()) s += " in " + p.group;
    return s + "\n";
}

// The rest of the line as one text ("" when nothing).
std::string rest_of(std::istringstream& in) {
    std::string r;
    std::getline(in >> std::ws, r);
    while (!r.empty() && (r.back() == ' ' || r.back() == '\t')) r.pop_back();
    return r;
}

std::string read_piece(std::istringstream& in, Placement& p) {
    if (!(in >> p.archetype >> p.x >> p.y >> p.z >> p.yaw >> p.box[0] >> p.box[1] >> p.box[2]))
        return "piece <arquetipo> <x> <y> <z> <giro> <caixa x y z>";
    for (double h : p.box)
        if (!(h > 0)) return "caixa precisa ser maior que zero";
    std::string word;
    int stage = 0;  // paint, spot, in: in this order
    while (in >> word) {
        if (word == "paint" && stage < 1) {
            for (int& c : p.paint) {
                std::string t;
                if (!(in >> t)) return "paint precisa de 6 cores (rrggbb ou -)";
                if (t == "-") continue;
                char* end = nullptr;
                const long v = std::strtol(t.c_str(), &end, 16);
                if (t.size() != 6 || *end) return "cor '" + t + "' nao e rrggbb";
                c = int(v);
            }
            stage = 1;
        } else if (word == "spot" && stage < 2) {
            double v[4];
            std::string name;
            if (!(in >> v[0] >> v[1] >> v[2] >> v[3] >> name)) return "spot <x> <y> <z> <giro> <Predio>";
            p.spot = num(v[0]) + " " + num(v[1]) + " " + num(v[2]) + " " + num(v[3]) + " " + name;
            stage = 2;
        } else if (word == "in") {
            p.group = rest_of(in);
            if (p.group.empty()) return "in <grupo>";
        } else {
            return "depois da caixa: paint, spot, in (nesta ordem); veio '" + word + "'";
        }
    }
    return "";
}

std::string read_fence_line(std::istringstream& in, Fence& f) {
    std::string open;
    if (!(in >> f.kind >> f.height >> open)) return "fence <tipo> <altura> <open|closed> <x z ...>";
    if (open != "open" && open != "closed") return "fence: open ou closed, veio '" + open + "'";
    f.closed = open == "closed";
    std::string parts[3], word;
    int at = 0;
    while (in >> word) {
        if (word == "gaps" && at == 0) at = 1;
        else if (word == "gates" && at == 1) at = 2;
        else parts[at] += (parts[at].empty() ? "" : " ") + word;
    }
    if (!fence_kind(f.kind) && f.kind != "cable") return "fence: tipo '" + f.kind + "' nao existe";
    if (!(f.height > 0)) return "fence: altura maior que zero";
    return read_fence(parts[0], parts[1], parts[2], f);
}

}  // namespace

std::string write_base(const BaseFile& b) {
    const BaseLot& l = b.lot;
    std::string s = "-- Base (feita pelo editor; plano-bases.md). So dados: o jogo nunca roda isto.\n";
    s += "base " + std::to_string(BASE_VERSION) + "\n";
    s += "lot " + num(l.x) + " " + num(l.y) + " " + num(l.z) + " " + num(l.width) + " " + num(l.depth) + "\n";
    s += "edge " + l.edge + "\n";
    if (l.hour >= 0) s += "hour " + num(l.hour) + "\n";
    for (auto [key, value] : {std::pair{"season", &l.season}, {"faction", &l.faction}, {"look", &l.look}})
        if (!value->empty()) s += std::string(key) + " " + *value + "\n";
    for (const std::string& o : l.objectives) s += "objective " + o + "\n";
    for (const FencePoint& p : l.entries) s += "entry " + num(p.x) + " " + num(p.z) + "\n";
    if (!l.border.empty()) {
        s += "border";
        for (const FencePoint& p : l.border) s += " " + num(p.x) + " " + num(p.z);
        s += "\n";
    }
    for (const BaseBuilding& d : b.buildings)
        s += "building " + d.name + " " + num(d.x) + " " + num(d.y) + " " + num(d.z) + " " + num(d.yaw) + (d.group.empty() || d.group == d.name ? "" : " as " + d.group) + "\n";
    for (const Placement& p : b.pieces) s += piece_line(p);
    for (const Fence& f : b.fences) s += fence_line(f);
    for (const Patrol& p : b.patrols) {
        s += "patrol " + p.name + " " + p.grade + "\n";
        for (const PatrolPoint& q : p.points) s += "point " + num(q.x) + " " + num(q.z) + (q.wait > 0 ? " wait " + num(q.wait) : "") + "\n";
    }
    return s;
}

std::string read_base(const std::string& text, BaseFile& out) {
    out = BaseFile{};
    out.lot.on = true, out.lot.objectives.clear();
    std::istringstream all(text);
    std::string line;
    int number = 0, version = 0;
    bool lot = false;
    while (std::getline(all, line)) {
        number++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream in(line);
        std::string word;
        if (!(in >> word) || word.rfind("--", 0) == 0) continue;
        auto bad = [&](const std::string& why) { return "linha " + std::to_string(number) + ": " + why + " (" + line + ")"; };
        auto done = [&] {  // nothing left on the line
            std::string extra;
            return !(in >> extra);
        };
        if (!version) {
            if (word != "base" || !(in >> version) || !done()) return bad("a primeira linha e 'base <versao>'");
            if (version < 1) return bad("versao invalida");
            if (version > BASE_VERSION) return bad("base feita por uma versao mais nova do jogo (" + std::to_string(version) + "); este le ate " + std::to_string(BASE_VERSION));
            continue;  // older versions: their changes go here, line by line, when there are any
        }
        BaseLot& l = out.lot;
        if (word == "lot") {
            if (lot) return bad("lot duas vezes");
            if (!(in >> l.x >> l.y >> l.z >> l.width >> l.depth) || !done() || !(l.width > 0) || !(l.depth > 0))
                return bad("lot <x> <y> <z> <largura> <fundo>, lados maiores que zero");
            lot = true;
        } else if (word == "edge") {
            if (!(in >> l.edge) || !done() || (l.edge != "south" && l.edge != "north" && l.edge != "east" && l.edge != "west"))
                return bad("edge south, north, east ou west");
        } else if (word == "hour") {
            if (!(in >> l.hour) || !done() || l.hour < 0 || l.hour >= 24) return bad("hour de 0 a 24");
        } else if (word == "season" || word == "faction" || word == "look") {
            std::string& v = word == "season" ? l.season : word == "faction" ? l.faction : l.look;
            if (!(in >> v) || !done()) return bad(word + " <palavra>");
        } else if (word == "objective") {
            std::string o;
            if (!(in >> o) || !done() || o != "keycard") return bad("objetivo conhecido: keycard");
            l.objectives.push_back(o);
        } else if (word == "entry") {
            FencePoint p;
            if (!(in >> p.x >> p.z) || !done()) return bad("entry <x> <z>");
            l.entries.push_back(p);
        } else if (word == "border") {
            if (!l.border.empty()) return bad("border duas vezes");
            for (FencePoint p; in >> p.x;) {
                if (!(in >> p.z)) return bad("border <x z x z ...>: falta o z");
                l.border.push_back(p);
            }
            if (!in.eof() || l.border.size() < 3) return bad("border <x z x z ...>: 3 pontos ou mais, so numeros");
        } else if (word == "building") {
            BaseBuilding d;
            if (!(in >> d.name >> d.x >> d.y >> d.z >> d.yaw)) return bad("building <Nome> <x> <y> <z> <giro> [as <grupo>]");
            std::string as;
            if (in >> as) {
                if (as != "as" || (d.group = rest_of(in)).empty()) return bad("depois do giro, so 'as <grupo>'");
            }
            out.buildings.push_back(d);
        } else if (word == "piece") {
            Placement p;
            if (const std::string why = read_piece(in, p); !why.empty()) return bad(why);
            out.pieces.push_back(p);
        } else if (word == "fence") {
            Fence f;
            if (const std::string why = read_fence_line(in, f); !why.empty()) return bad(why);
            out.fences.push_back(f);
        } else if (word == "patrol") {
            Patrol p;
            if (!(in >> p.name >> p.grade) || !done() || !word_ok(p.name) || (p.grade != "C" && p.grade != "B" && p.grade != "A"))
                return bad("patrol <nome> <C|B|A>");
            for (const Patrol& q : out.patrols)
                if (q.name == p.name) return bad("patrulha '" + p.name + "' duas vezes");
            out.patrols.push_back(p);
        } else if (word == "point") {
            PatrolPoint q;
            if (out.patrols.empty()) return bad("point antes de uma patrol");
            if (!(in >> q.x >> q.z)) return bad("point <x> <z> [wait <segundos>]");
            std::string w;
            if (in >> w && (w != "wait" || !(in >> q.wait) || q.wait < 0 || !done())) return bad("point <x> <z> [wait <segundos>]");
            out.patrols.back().points.push_back(q);
        } else {
            return bad("palavra desconhecida '" + word + "'");
        }
    }
    if (!version) return "arquivo vazio: a primeira linha e 'base <versao>'";
    if (!lot) return "falta a linha lot";
    for (const Patrol& p : out.patrols)
        if (p.points.empty()) return "patrulha '" + p.name + "' sem pontos";
    if (out.lot.objectives.empty()) out.lot.objectives = {"keycard"};
    return "";
}

std::vector<Placement> building_pieces(const std::vector<Placement>& ready, const std::string& name, double x, double y, double z,
                                       double yaw, const std::string& group) {
    std::vector<Placement> all;
    for (size_t i = 0; i < ready.size(); i++) {
        Placement q = ready[i];
        if (i == 0 || i == ready.size() / 2 || i + 1 == ready.size())  // where it was placed (edits_renew.cpp)
            q.spot = num(q.x) + " " + num(q.y) + " " + num(q.z) + " " + num(q.yaw) + " " + name;
        turn_about(yaw, q.x, q.z);
        q.x += x, q.y += y, q.z += z, q.yaw += yaw, q.group = group, q.name.clear();
        all.push_back(q);
    }
    return all;
}

std::string put_base(World& w, const BaseFile& b) {
    const BaseLot& l = b.lot;
    std::vector<Placement> pieces;
    for (const BaseBuilding& d : b.buildings) {
        auto ready = w.buildings.find(d.name);
        if (ready == w.buildings.end()) return "predio '" + d.name + "' nao existe (building{} da fase)";
        for (Placement& p : building_pieces(ready->second, d.name, l.x + d.x, l.y + d.y, l.z + d.z, d.yaw, d.group.empty() ? d.name : d.group))
            pieces.push_back(p);
    }
    for (Placement p : b.pieces) p.x += l.x, p.y += l.y, p.z += l.z, pieces.push_back(p);
    int n = 0;
    for (Placement& p : pieces) {
        p.name = "base_" + std::to_string(++n);
        if (!ensure_archetype(w, p.archetype)) return "peca '" + p.archetype + "' nao existe na fase";
        if (!power_point(w, p)) add_object(w, placed_object(w, p));
        w.placed.push_back(p);
    }
    n = 0;
    for (Fence f : b.fences) {
        for (FencePoint& q : f.points) q.x += l.x, q.z += l.z;
        f.name = "base_fence_" + std::to_string(++n);
        w.fences.push_back(f);
    }
    for (Patrol p : b.patrols) {
        for (PatrolPoint& q : p.points) q.x += l.x, q.z += l.z;
        for (const Patrol& o : w.patrols)
            if (o.name == p.name) return "patrulha '" + p.name + "' esta no mapa e na base";
        w.patrols.push_back(p);
    }
    w.base = l;
    for (auto* points : {&w.base.entries, &w.base.border})
        for (FencePoint& q : *points) q.x += l.x, q.z += l.z;
    return "";
}
