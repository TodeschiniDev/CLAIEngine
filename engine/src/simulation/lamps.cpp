// Lamps and how lit a place is. The match reads it, so only its own math (the same on every machine).
#include "lamps.h"
#include "commands.h"
#include "detmath.h"
#include <algorithm>
#include <cmath>

namespace {

double number(const Object& o, const std::string& name) {
    auto it = o.values.find(name);
    return it == o.values.end() || it->second.text ? 0 : it->second.number;
}

// off = "broken dark": any of those values set puts the lamp out (shot out, or its building without power).
bool any_set(const Object& o, const std::string& names) {
    for (size_t a = 0; a < names.size();) {
        const size_t b = std::min(names.find(' ', a), names.size());
        if (b > a && number(o, names.substr(a, b - a)) != 0) return true;
        a = b + 1;
    }
    return false;
}

void place(const World& w, const Object& o, const LampRule& r, LitLamp& out) {
    const Vector3 p = w.physics.position(o.body);
    double side[3], ahead[3];  // its x and z in the world
    if (!r.behavior.empty()) {
        const double f = number(o, r.turn);
        ahead[0] = mat::sin(f), ahead[1] = 0, ahead[2] = mat::cos(f);
        side[0] = ahead[2], side[1] = 0, side[2] = -ahead[0];
    } else {
        float q[4];
        w.physics.rotation(o.body, q);
        const double x = q[0], y = q[1], z = q[2], s = q[3];
        side[0] = 1 - 2 * (y * y + z * z), side[1] = 2 * (x * y + z * s), side[2] = 2 * (x * z - y * s);
        ahead[0] = 2 * (x * z + y * s), ahead[1] = 2 * (y * z - x * s), ahead[2] = 1 - 2 * (x * x + y * y);
    }
    const double low = r.tilt * mat::PI / 180, flat = mat::cos(low);
    out.rule = &r, out.holder = &o;
    out.at = {p.x + side[0] * r.at.x + ahead[0] * r.at.z, p.y - o.half_height + r.at.y, p.z + side[2] * r.at.x + ahead[2] * r.at.z};
    out.way = {ahead[0] * flat, -mat::sin(low), ahead[2] * flat};
}

double smooth(double a, double b, double x) {
    const double t = std::clamp((x - a) / (b - a), 0.0, 1.0);
    return t * t * (3 - 2 * t);
}

}  // namespace

bool lamp_of(const World& w, const Object& o, LitLamp& out) {
    for (const LampRule& r : w.lamps)
        if (!r.archetype.empty() && r.archetype == o.archetype) return place(w, o, r, out), true;
    return false;
}

bool beacon_lamp(const World& w, LitLamp& out) {
    const Beacon& f = w.beacon;
    if (!f.exists || f.archetype.empty()) return false;
    for (const Object& o : w.state.objects) {
        if (o.archetype != f.archetype) continue;
        const Vector3 p = w.physics.position(o.body);
        const double c = mat::cos(o.yaw), s = mat::sin(o.yaw), turn = double(w.state.step) * STEP_SECONDS * f.yaw, flat = mat::cos(f.tilt);
        out.rule = &f.lamp, out.holder = &o;
        out.at = {p.x + c * f.pos.x + s * f.pos.z, p.y - o.half_height + f.pos.y, p.z - s * f.pos.x + c * f.pos.z};
        out.way = {mat::cos(turn) * flat, mat::sin(f.tilt), mat::sin(turn) * flat};
        return true;
    }
    return false;
}

std::vector<LitLamp> lamps_on(const World& w) {
    std::vector<LitLamp> all;
    if (w.lamps.empty() && !w.beacon.exists) return all;
    const bool night = !w.daylight.exists || sky_at(hour_now(w)).night;
    if (LitLamp b; night && beacon_lamp(w, b)) all.push_back(b);
    for (const Object& o : w.state.objects)
        for (const LampRule& r : w.lamps) {
            if (r.behavior.empty() ? r.archetype != o.archetype : r.behavior != o.behavior) continue;
            if ((r.night && !night) || any_set(o, r.off) || (!r.on.empty() && number(o, r.on) == 0)) continue;
            LitLamp l;
            place(w, o, r, l), all.push_back(l);
        }
    return all;
}

double light_at(const World& w, const Vector3& p, const Object* self) {
    const uint32_t own = self ? self->body : PhysicsWorld::NO_BODY;
    double level = 1;  // without daylight{}: always day
    if (w.daylight.exists) {
        const SkyNow s = sky_at(hour_now(w));
        // By day everything is seen; as the sky darkens the open keeps a little (the moon), the shadow nothing.
        level = s.day;
        if (level < 1 && s.sun > 0) {
            constexpr double FAR = 60;
            const bool open = w.physics.raycast(p, {p.x + s.way[0] * FAR, p.y + s.way[1] * FAR, p.z + s.way[2] * FAR}, nullptr, own) < 0;
            if (open) level += 0.25;
        }
    }
    if (level >= 1) return 1;
    for (const LitLamp& l : lamps_on(w)) {
        const double d[3] = {p.x - l.at.x, p.y - l.at.y, p.z - l.at.z};
        const double far = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (far >= l.rule->range || l.holder == self) continue;
        const double rim = mat::cos(l.rule->angle * mat::PI / 180);
        const double toward = far > 0.01 ? (d[0] * l.way.x + d[1] * l.way.y + d[2] * l.way.z) / far : 1;
        const double a = 1 - far / l.rule->range, give = l.rule->intensity * a * a * smooth(rim, rim + (1 - rim) * 0.3, toward);  // as lighting.glsl
        if (give < 0.01) continue;
        uint32_t met = PhysicsWorld::NO_BODY;  // from the thing to the lamp, which may stand in its own way
        const double hit = w.physics.raycast(p, l.at, &met, own);
        if (hit >= 0 && met != l.holder->body && hit * far < far - 0.3) continue;
        level += give * 3;
        if (level >= 1) return 1;
    }
    return level;
}
