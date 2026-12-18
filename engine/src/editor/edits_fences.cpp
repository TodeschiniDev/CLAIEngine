// The wall and fence commands of the editor (fence_new, fence_add, ...).
#include "edits.h"
#include "edits_text.h"
#include "fence.h"
#include "power_grid.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {

constexpr double SLIVER = 1;  // m of wall between two gaps: less is not worth keeping

// A gap that touches another of its stretch (or leaves only a sliver of wall between) is one with it: one wide gate.
// Returns where it is now.
int join_gaps(Fence& f, int at) {
    for (int i = 0; i < int(f.gaps.size()); i++) {
        FenceGap &g = f.gaps[size_t(at)], &o = f.gaps[size_t(i)];
        const double length = fence_length(f, g.stretch), a = g.along * length, b = o.along * length;
        if (i == at || o.stretch != g.stretch || std::fabs(a - b) - (g.width + o.width) / 2 >= SLIVER) continue;
        const double from = std::max(0.0, std::min(a - g.width / 2, b - o.width / 2)), to = std::min(length, std::max(a + g.width / 2, b + o.width / 2));
        if (to - from > 30) continue;
        o = {g.stretch, (from + to) / 2 / length, to - from, g.gate || o.gate};  // the older one stays: its gate keeps its name
        f.gaps.erase(f.gaps.begin() + at);
        at = i > at ? i - 1 : i, i = -1;  // the wider one may reach another
    }
    return at;
}

}  // namespace

EditResult Edits::fence_command(const std::string& verb, std::istringstream& in) {
    EditResult r;
    std::vector<double> v;
    std::string name, kind;
    if (verb == "fence_new") {
        if (!(in >> kind) || !fence_kind(kind) || !numbers(in, 3, v) || v[0] < 0.3 || v[0] > (kind == "cable" ? 14 : 8))
            return fail("fence_new <wall|wood|wire|cable> <altura> <x> <z>. Exemplo: fence_new wall 2.85 10 5");
        const std::string b = next_fence();
        doc.fences.push_back(Fence{b, kind, v[0], false, {{v[1], v[2]}}, {}});
        r.fence = b, r.fence_point = 0;
    } else {
        in >> name;
        auto it = std::find_if(doc.fences.begin(), doc.fences.end(), [&](const Fence& f) { return f.name == name; });
        if (it == doc.fences.end()) return fail("muro '" + name + "' nao existe");
        const Fence before = *it;
        auto& pts = it->points;
        auto point = [&](double i) { return i >= 0 && i < double(pts.size()); };
        auto gap = [&](double i) { return i >= 0 && i < double(it->gaps.size()); };
        auto wide = [](double width) { return width >= 0.5 && width <= 30; };
        r.fence = name;
        if (verb == "fence_add" && numbers(in, 2, v)) {
            pts.push_back({v[0], v[1]}), r.fence_point = int(pts.size()) - 1, keep_gaps(before, *it);
        } else if (verb == "fence_insert" && numbers(in, 3, v) && v[0] >= 0 && v[0] <= double(pts.size())) {
            pts.insert(pts.begin() + long(v[0]), FencePoint{v[1], v[2]}), r.fence_point = int(v[0]), keep_gaps(before, *it);
        } else if (verb == "fence_move" && numbers(in, 3, v) && point(v[0])) {
            const FencePoint was = pts[size_t(v[0])];
            pts[size_t(v[0])] = {v[1], v[2]}, r.fence_point = int(v[0]);
            if (it->kind == "cable")  // the lines that start at this pole come along
                for (Fence& o : doc.fences)
                    if (&o != &*it && o.kind == "cable")
                        for (FencePoint& q : o.points)
                            if (std::hypot(q.x - was.x, q.z - was.z) <= POWER_JOIN) q = {v[1], v[2]};
        } else if (verb == "fence_erase" && numbers(in, 1, v) && point(v[0])) {
            if (pts.size() == 1) doc.fences.erase(it), r.fence.clear();  // the last point: the wall goes
            else pts.erase(pts.begin() + long(v[0])), r.fence_point = std::max(0, int(v[0]) - 1), keep_gaps(before, *it);
        } else if (verb == "fence_set" && in >> kind && fence_kind(kind) && numbers(in, 1, v) && v[0] >= 0.3 && v[0] <= 8) {
            it->kind = kind, it->height = v[0];
        } else if (verb == "fence_close" && in >> kind && (kind == "on" || kind == "off") && pts.size() > 2) {
            it->closed = kind == "on", keep_gaps(before, *it);
        } else if (verb == "fence_gate" && numbers(in, 3, v) && v[0] >= 0 && v[0] < fence_stretches(*it) && v[1] >= 0 && v[1] <= 1 && wide(v[2])) {
            int gate = 0;
            it->gaps.push_back({int(v[0]), v[1], v[2], in >> gate && gate == 1}), r.fence_gap = join_gaps(*it, int(it->gaps.size()) - 1);
        } else if (verb == "fence_gate_width" && numbers(in, 2, v) && gap(v[0]) && wide(v[1])) {
            it->gaps[size_t(v[0])].width = v[1], r.fence_gap = join_gaps(*it, int(v[0]));
        } else if (verb == "fence_gate_leaf" && numbers(in, 1, v) && gap(v[0]) && in >> kind && (kind == "on" || kind == "off")) {
            it->gaps[size_t(v[0])].gate = kind == "on", r.fence_gap = int(v[0]);
        } else if (verb == "fence_gate_erase" && numbers(in, 1, v) && gap(v[0])) {
            it->gaps.erase(it->gaps.begin() + long(v[0]));
        } else if (verb == "fence_delete") {
            doc.fences.erase(it), r.fence.clear();
        } else {
            return fail("muro: fence_new tipo altura x z, fence_add m x z, fence_insert m i x z, fence_move m i x z, fence_erase m i, "
                        "fence_set m tipo altura, fence_close m on|off, fence_gate m trecho parte largura (0.5 a 30) [1 = com portao], fence_gate_leaf m vao on|off, "
                        "fence_gate_width m vao largura, fence_gate_erase m vao, fence_delete m");
        }
    }
    r.fences = true;
    r.message = r.fence.empty() ? "muro apagado" : r.fence + " mudado";
    return r;
}

std::string Edits::next_fence() const {
    int top = 0;
    for (const Fence& f : doc.fences) top = std::max(top, f.name.size() > 6 ? std::atoi(f.name.c_str() + 6) : 0);
    char b[32];
    std::snprintf(b, sizeof b, "fence_%03d", top + 1);
    return b;
}

const Fence* Edits::fence(const std::string& name) const {
    for (const Fence& f : doc.fences)
        if (f.name == name) return &f;
    return nullptr;
}

std::string Edits::fences_lua() const {
    std::string s;
    for (const Fence& f : doc.fences) {
        if (in_base(f)) continue;
        std::string points, gaps, gates;
        for (const FencePoint& p : f.points) points += (points.empty() ? "" : " ") + num(p.x) + " " + num(p.z);
        for (const FenceGap& g : f.gaps) gaps += (gaps.empty() ? "" : " ") + std::to_string(g.stretch) + " " + num(g.along) + " " + num(g.width);
        for (size_t i = 0; i < f.gaps.size(); i++)
            if (f.gaps[i].gate) gates += (gates.empty() ? "" : " ") + std::to_string(i);
        s += "fence { name = \"" + f.name + "\", kind = \"" + f.kind + "\", height = " + num(f.height) + (f.closed ? ", closed = true" : "") +
             ", points = \"" + points + "\"" + (gaps.empty() ? "" : ", gaps = \"" + gaps + "\"") + (gates.empty() ? "" : ", gates = \"" + gates + "\"") + " }\n";
    }
    return s;
}
