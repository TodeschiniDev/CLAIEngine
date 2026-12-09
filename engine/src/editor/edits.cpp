#include "edits.h"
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
        r.reload = true, r.message = verb == "undo" ? "desfeito" : "refeito";
        return r;
    }
    const Doc before = doc;
    EditResult r;
    std::vector<double> v;
    if (verb == "place") {
        Placement p;
        if (!(in >> p.archetype) || !numbers(in, 3, v)) return fail("place <arquetipo> <x> <y> <z> [giro] [tamanho]. Exemplo: place rock 10 0 5");
        p.x = v[0], p.y = v[1], p.z = v[2];
        double extra;
        if (in >> extra) p.yaw = extra;
        if (in >> extra) p.size = extra;
        if (p.size <= 0) return fail("tamanho precisa ser maior que zero");
        p.name = next_name();
        doc.placed.push_back(p);
        r.reload = true, r.message = p.name + " colocado";
    } else if (verb == "move" || verb == "turn" || verb == "resize" || verb == "delete") {
        std::string name;
        in >> name;
        Placement* p = find_mut(name);
        if (!p) return fail("objeto '" + name + "' nao foi colocado pelo editor");
        if (verb == "delete") {
            doc.placed.erase(doc.placed.begin() + (p - doc.placed.data()));
        } else if (verb == "move") {
            if (!numbers(in, 3, v)) return fail("move <nome> <x> <y> <z>");
            p->x = v[0], p->y = v[1], p->z = v[2];
        } else if (!numbers(in, 1, v)) {
            return fail(verb + " <nome> <numero>");
        } else if (verb == "turn") {
            p->yaw = v[0];
        } else {
            if (v[0] <= 0) return fail("tamanho precisa ser maior que zero");
            p->size = v[0];
        }
        r.reload = true, r.message = name + (verb == "delete" ? " apagado" : " mudado");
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
        return fail("comando '" + verb + "' nao existe (place, move, turn, resize, delete, adjust, undo, redo)");
    }
    past.push_back(before);
    future.clear();
    return r;
}

std::string Edits::to_lua() const {
    std::string s =
        "-- Escrito pelo editor (Tab no jogo). Pode mudar a mao; o editor reescreve tudo ao mudar algo.\n"
        "-- place{}: objeto parado (modelo do arquetipo). adjust{}: numero de um arquetipo (vale sobre o level.lua).\n";
    for (const Placement& p : doc.placed)
        s += "place { name = \"" + p.name + "\", archetype = \"" + p.archetype + "\", x = " + num(p.x) + ", y = " +
             num(p.y) + ", z = " + num(p.z) + ", yaw = " + num(p.yaw) + ", size = " + num(p.size) + " }\n";
    for (const Adjustment& a : doc.adjustments) {
        s += "adjust { \"" + a.archetype + "\", \"" + a.field + "\"";
        for (double x : a.values) s += ", " + num(x);
        s += " }\n";
    }
    return s;
}
