// Patrol files, the soldiers they make, and what a soldier sees.
#include "patrol.h"
#include "bush.h"
#include "detmath.h"
#include "world.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

std::string patrol_path(const std::string& name) { return "patrols/" + name + ".patrol"; }

std::string write_patrol(const Patrol& p) {
    std::string s = "-- patrulha feita pelo editor: o soldado anda pelos pontos, em volta (espera = segundos parado ali)\n";
    char b[96];
    if (p.grade != "C") s += "grade " + p.grade + "\n";
    for (const PatrolPoint& q : p.points) {
        if (q.wait > 0) std::snprintf(b, sizeof b, "point %.2f %.2f wait %.1f\n", q.x, q.z, q.wait);
        else std::snprintf(b, sizeof b, "point %.2f %.2f\n", q.x, q.z);
        s += b;
    }
    return s;
}

std::string read_patrol(const std::string& text, Patrol& out) {
    std::istringstream in(text);
    std::string line;
    out.points.clear(), out.grade = "C";
    while (std::getline(in, line)) {
        std::istringstream l(line);
        std::string word;
        if (!(l >> word) || word.rfind("--", 0) == 0) continue;
        if (word == "grade") {
            if (!(l >> out.grade) || (out.grade != "C" && out.grade != "B" && out.grade != "A") || (l >> word)) return "grade C, B ou A: " + line;
            continue;
        }
        if (word != "point") return "linha desconhecida: " + line;
        PatrolPoint p;
        if (!(l >> p.x >> p.z)) return "ponto sem x z: " + line;
        if (l >> word) {
            if (word != "wait" || !(l >> p.wait) || p.wait < 0) return "depois do ponto, so 'wait <segundos>': " + line;
        }
        out.points.push_back(p);
    }
    if (out.points.empty()) return "patrulha sem pontos";
    return "";
}

void sync_patrol_soldiers(World& w) {
    const PatrolSoldier& s = w.patrol_soldier;
    if (!s.defined) return;
    auto has_patrol = [&](const std::string& name) {
        return std::any_of(w.patrols.begin(), w.patrols.end(), [&](const Patrol& p) { return p.name == name; });
    };
    for (const Object& o : w.state.objects)
        if (o.behavior == s.behavior && o.values.count("patrol") && !has_patrol(o.name)) w.to_destroy.push_back(o.name);
    if (!w.loading) apply_requests(w);
    for (const Patrol& p : w.patrols) {
        if (find_object(w, p.name)) continue;
        Object o;
        o.name = p.name, o.shape = ShapeKind::capsule, o.behavior = s.behavior, o.archetype = s.archetype;
        o.radius = s.radius, o.half_height = s.height / 2;
        o.color[0] = 0.35f, o.color[1] = 0.42f, o.color[2] = 0.25f;
        const PatrolPoint& first = p.points.front();
        const double ground = w.terrain.enabled ? terrain_height(w.terrain, first.x, first.z) : 0;
        o.origin = {first.x, ground + s.height / 2 + 0.05, first.z};
        o.values["patrol"] = Value{false, 1, ""};
        add_object(w, o);
    }
}

double sight(const World& w, size_t self, size_t target, double range, double angle, double dir_x, double dir_z, double stature) {
    const Object& a = w.state.objects[self];
    const Object& b = w.state.objects[target];
    const Vector3 pa = w.physics.position(a.body), pb = w.physics.position(b.body);
    const double dx = pb.x - pa.x, dz = pb.z - pa.z, flat = std::sqrt(dx * dx + dz * dz);
    if (flat > range) return 0;
    const double dl = std::sqrt(dir_x * dir_x + dir_z * dir_z);
    if (flat > 0.5 && dl > 0 && (dx * dir_x + dz * dir_z) / (flat * dl) < mat::cos(angle * 3.14159265358979323846 / 180)) return 0;
    // The eye: near the top of the soldier, pushed out of its own body toward the target.
    const double out = flat > 0 ? (a.radius + 0.05) / flat : 0;
    const Vector3 eye{pa.x + dx * out, pa.y + a.half_height * 0.8, pa.z + dz * out};
    double seen = 0;
    // Head and chest, measured from its feet; 'stature' < 1 = lower (crouching), as if that much shorter.
    const double heights[2] = {-b.half_height + stature * b.half_height * 1.75, -b.half_height + stature * b.half_height};
    for (double h : heights) {
        const Vector3 to{pb.x, pb.y + h, pb.z};
        const double ex = to.x - eye.x, ey = to.y - eye.y, ez = to.z - eye.z;
        const double length = std::sqrt(ex * ex + ey * ey + ez * ez);
        if (bush_between(w, eye, to) >= BUSH_HIDES) continue;  // lost in the tall grass
        uint32_t body = PhysicsWorld::NO_BODY;
        std::vector<uint32_t> panes;  // seen through
        double hit = w.physics.raycast(eye, to, &body);
        while (hit >= 0 && body < w.glass_body.size() && w.glass_body[body] && panes.size() < 4)
            panes.push_back(body), hit = w.physics.raycast(eye, to, &body, PhysicsWorld::NO_BODY, panes);
        // Free if nothing, or only the target's own body (its surface is within its radius of the point).
        if (hit < 0 || hit * length >= length - (b.radius > 0 ? b.radius : b.half_height) - 0.05) seen += 0.5;
    }
    return seen;
}
