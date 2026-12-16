// Paint on the sides of placed blocks: paint <piece> <side> <rrggbb|none> [block] | paint_inside <set> <rrggbb|none>.
// A wall is many blocks (its doors and windows cut it): one side of it = the faces in the same plane that touch.
#include "edits.h"
#include "edits_text.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {

// A face in the world: its middle, the way it looks, and its half sizes along t (level) and up. Top and bottom: no t.
struct Face {
    double at[3], normal[3], t[3], wide, high;
};

Face face_of(const Placement& p, int side) {
    const double a = p.yaw * 3.14159265358979323846 / 180, c = std::cos(a), s = std::sin(a), sign = side % 2 ? -1 : 1;
    const double x[3] = {c, 0, -s}, z[3] = {s, 0, c};
    Face f{{p.x, p.y + p.box[1], p.z}, {0, side / 2 == 1 ? sign : 0, 0}, {0, 0, 0}, 0, p.box[1]};
    if (side / 2 != 1) {
        for (int i = 0; i < 3; i++) f.normal[i] = sign * (side < 2 ? x : z)[i], f.t[i] = (side < 2 ? z : x)[i];
        f.wide = side < 2 ? p.box[2] : p.box[0];
    }
    for (int i = 0; i < 3; i++) f.at[i] += f.normal[i] * p.box[side / 2];
    return f;
}

double dot(const double a[3], const double b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

bool in_one_plane(const Face& a, const Face& b) {
    constexpr double NEAR = 0.02;
    if (dot(a.normal, b.normal) < 0.9999) return false;
    const double d[3] = {b.at[0] - a.at[0], b.at[1] - a.at[1], b.at[2] - a.at[2]};
    return std::fabs(dot(d, a.normal)) < NEAR && std::fabs(dot(d, a.t)) < a.wide + b.wide + NEAR && std::fabs(d[1]) < a.high + b.high + NEAR;
}

bool contains(const Placement& p, const double at[3]) {
    const double a = p.yaw * 3.14159265358979323846 / 180, c = std::cos(a), s = std::sin(a), dx = at[0] - p.x, dz = at[2] - p.z;
    return std::fabs(c * dx - s * dz) < p.box[0] && std::fabs(s * dx + c * dz) < p.box[2] && at[1] > p.y && at[1] < p.y + 2 * p.box[1];
}

// Floors and roofs (as in edits_groups.cpp): their rims are not part of the wall beside them.
bool slab(const Placement& p) { return p.box[0] >= 0.9 && p.box[2] >= 0.9 && p.box[1] <= 0.5; }

}  // namespace

std::vector<Edits::Side> Edits::wall_side(const std::string& name, int side) const {
    const Placement* first = find(name);
    if (!first || side < 0 || side > 5) return {};
    std::vector<Side> found{{name, side}};
    if (side / 2 == 1) return found;  // a floor or a ceiling: one block already
    std::vector<Face> faces{face_of(*first, side)};
    for (size_t i = 0; i < faces.size(); i++)
        for (const Placement& p : doc.placed) {
            if (p.group != first->group || slab(p) != slab(*first) || std::any_of(found.begin(), found.end(), [&](const Side& f) { return f.piece == p.name; })) continue;
            for (int k : {0, 1, 4, 5})
                if (const Face f = face_of(p, k); in_one_plane(faces[i], f)) {
                    found.push_back({p.name, k}), faces.push_back(f);
                    break;
                }
        }
    return found;
}

// The walls' sides that look into a room: in front of them there is a floor below and a roof above, of the building.
std::vector<Edits::Side> Edits::inside_of(const std::vector<std::string>& names) const {
    std::vector<const Placement*> all;
    for (const std::string& n : names)
        if (const Placement* p = find(n)) all.push_back(p);
    std::vector<Side> found;
    for (const Placement* p : all) {
        if (slab(*p) || std::min(p->box[0], p->box[2]) > 0.25 || std::max(p->box[0], p->box[2]) < 0.3) continue;  // not a wall
        for (int side : {0, 1, 4, 5}) {
            const Face f = face_of(*p, side);
            const double at[3] = {f.at[0] + f.normal[0] * 0.05, f.at[1], f.at[2] + f.normal[2] * 0.05};
            bool floor = false, roof = false, covered = false;
            for (const Placement* q : all) {
                covered = covered || (q != p && contains(*q, at));
                if (!slab(*q)) continue;
                const double level[3] = {at[0], q->y + q->box[1], at[2]};
                if (contains(*q, level)) (level[1] < at[1] ? floor : roof) = true;
            }
            if (floor && roof && !covered) found.push_back({p->name, side});
        }
    }
    return found;
}

std::array<std::array<double, 3>, 4> Edits::corners(const Side& side) const {
    std::array<std::array<double, 3>, 4> r{};
    const Placement* p = find(side.piece);
    if (!p) return r;
    Face f = face_of(*p, side.side);
    double up[3] = {0, 1, 0};
    if (side.side / 2 == 1) {  // top or bottom: both directions are level
        const Face x = face_of(*p, 0), z = face_of(*p, 4);
        for (int i = 0; i < 3; i++) f.t[i] = x.normal[i], up[i] = z.normal[i];
        f.wide = p->box[0], f.high = p->box[2];
    }
    for (int k = 0; k < 4; k++)
        for (int i = 0; i < 3; i++)
            r[size_t(k)][size_t(i)] = f.at[i] + f.normal[i] * 0.02 + f.t[i] * f.wide * (k == 0 || k == 3 ? -1 : 1) + up[i] * f.high * (k < 2 ? -1 : 1);
    return r;
}

EditResult Edits::paint_command(const std::string& verb, std::istringstream& in) {
    EditResult r;
    const std::string example = verb == "paint" ? "paint <peca> <lado 0 a 5> <rrggbb|none> [block]. Exemplo: paint placed_3 4 c04030"
                                                : "paint_inside <@Predio ou pecas> <rrggbb|none>. Exemplo: paint_inside @Posto d8d0b0";
    std::string who, color, only;
    int side = -1;
    in >> who;
    if (verb == "paint" && !(in >> side)) return fail(example);
    in >> color >> only;
    const bool hex = color.size() == 6 && color.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos;
    if ((!hex && color != "none") || (verb == "paint" && (side < 0 || side > 5))) return fail(example);
    std::vector<Side> sides;
    if (verb == "paint") {
        if (!find(who)) return fail("objeto '" + who + "' nao foi colocado pelo editor");
        sides = only == "block" ? std::vector<Side>{{who, side}} : wall_side(who, side);
    } else {
        std::vector<std::string> names;
        for (const std::string& g : groups())
            if (set_text(pieces_of(g)) == who) names = pieces_of(g);
        if (names.empty()) return fail("nao ha predio " + who);
        sides = inside_of(names);
        if (sides.empty()) return fail("nao achei paredes por dentro de " + who + " (precisa de piso e teto)");
    }
    const int rgb = hex ? int(std::strtol(color.c_str(), nullptr, 16)) : -1;
    for (const Side& s : sides) find_mut(s.piece)->paint[size_t(s.side)] = rgb;
    r.objects = true, r.message = std::to_string(sides.size()) + " lados pintados";
    return r;
}
