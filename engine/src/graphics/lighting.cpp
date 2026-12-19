// The light of a frame, from the world: sky, sun or moon, lights, lamps, the flash of a shot, the beacon.
#include "commands.h"
#include "scene.h"
#include <algorithm>
#include <cmath>

namespace {
// A light's position: its object's or its fixed one. False if the followed object is gone.
bool light_position(const World& m, const std::string& object, const Vector3& fixed, float r[3]) {
    Vector3 p = fixed;
    bool found = object.empty();
    for (const Object& o : m.state.objects)
        if (!object.empty() && o.name == object) p = m.physics.position(o.body), found = true;
    r[0] = float(p.x), r[1] = float(p.y), r[2] = float(p.z);
    return found;
}
// Light strength by the object's fuel: 1 with plenty, falls below the reserve, 0 when empty.
float strength(const World& m, const std::string& object, const std::string& fuel, double low_fuel) {
    if (fuel.empty()) return 1;
    for (const Object& o : m.state.objects) {
        if (o.name != object) continue;
        auto it = o.values.find(fuel);
        if (it == o.values.end() || it->second.text) return 1;
        double f = low_fuel > 0 ? it->second.number / low_fuel : (it->second.number > 0 ? 1 : 0);
        return float(std::fmax(0.0, std::fmin(1.0, f)));
    }
    return 1;
}

// daylight{} and lamp{}: the sky of the hour and the lamps nearest to 'near_to' (nullptr = the first ones).
void add_daylight(const World& m, const float* near_to, Lighting& l) {
    const bool bright = m.daylight.exists && !m.daylight.bright.empty() && switch_is_on(m, m.daylight.bright);
    if (m.daylight.exists) {
        const SkyNow s = sky_at(bright ? 12 : hour_now(m));
        for (int i = 0; i < 3; i++) l.sky[i] = l.fog[i] = float(s.sky[i]), l.sun_way[i] = float(s.way[i]), l.sun_color[i] = float(s.sun_color[i]);
        l.ambient_light = float(s.ambient), l.sun = float(s.sun);
    }
    if (bright) return;
    struct Ranked { float far; LitLamp lamp; };
    std::vector<Ranked> all;
    for (const LitLamp& q : lamps_on(m)) {
        const float d[3] = {near_to ? float(q.at.x) - near_to[0] : 0, near_to ? float(q.at.y) - near_to[1] : 0, near_to ? float(q.at.z) - near_to[2] : 0};
        all.push_back({q.rule == &m.beacon.lamp ? 0 : std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), q});
    }
    std::stable_sort(all.begin(), all.end(), [](const Ranked& a, const Ranked& b) { return a.far < b.far; });
    // The ones left out fade before they go: nothing pops as the player walks.
    const float last = near_to && all.size() > size_t(Lighting::MOST_LAMPS) ? all[size_t(Lighting::MOST_LAMPS)].far : 1e9f;
    for (const Ranked& r : all) {
        if (int(l.lamps.size()) >= Lighting::MOST_LAMPS) break;
        Lighting::Lamp q;
        const float give = float(r.lamp.rule->intensity) * std::min(1.0f, (last - r.far) / 6);
        if (give <= 0) continue;
        q.at[0] = float(r.lamp.at.x), q.at[1] = float(r.lamp.at.y), q.at[2] = float(r.lamp.at.z);
        q.way[0] = float(r.lamp.way.x), q.way[1] = float(r.lamp.way.y), q.way[2] = float(r.lamp.way.z);
        for (int i = 0; i < 3; i++) q.color[i] = r.lamp.rule->color[i] * give;
        q.range = float(r.lamp.rule->range), q.angle = float(r.lamp.rule->angle) * 0.0174533f, q.skip = float(r.lamp.rule->skip);
        if (r.lamp.rule == &m.beacon.lamp) {  // its color now: calm or alarm, pulsing
            const BeaconNow b = beacon_now(m);
            for (int i = 0; i < 3; i++) q.color[i] = b.color[i] * give * b.strength;
        }
        l.lamps.push_back(q);
    }
}
}  // namespace

BeaconNow beacon_now(const World& m) {
    const Beacon& f = m.beacon;
    BeaconNow b;
    if (!f.exists) return b;
    const Object* on = nullptr;
    b.angle = float(double(m.state.step) * STEP_SECONDS * f.yaw);
    if (f.archetype.empty()) {
        light_position(m, f.object, f.pos, b.at);
        const float ci = std::cos(float(f.tilt));
        b.way[0] = std::cos(b.angle) * ci, b.way[1] = std::sin(float(f.tilt)), b.way[2] = std::sin(b.angle) * ci;
    } else if (LitLamp q; beacon_lamp(m, q)) {
        on = q.holder;
        b.at[0] = float(q.at.x), b.at[1] = float(q.at.y), b.at[2] = float(q.at.z);
        b.way[0] = float(q.way.x), b.way[1] = float(q.way.y), b.way[2] = float(q.way.z);
    } else {
        return b;
    }
    b.there = true;
    const auto value = on && !f.alarm.empty() ? on->values.find(f.alarm) : std::map<std::string, Value>::const_iterator{};
    const bool alarm = on && !f.alarm.empty() && value != on->values.end() && value->second.number != 0;
    for (int i = 0; i < 3; i++) b.color[i] = alarm ? f.alarm_color[i] : f.color[i];
    if (alarm) b.strength = 0.25f + 1.25f * float(std::pow(0.5 + 0.5 * std::sin(double(m.state.step) * STEP_SECONDS * 8), 2));  // 1.3 a second
    return b;
}

// The glowing balls where the lamps are.
void add_bulbs(const World& m, const SceneMeshes& meshes, std::vector<DrawItem>& scene) {
    const float upright[4] = {0, 0, 0, 1};
    if (const BeaconNow b = beacon_now(m); m.beacon.bulb > 0 && b.there) {
        DrawItem d;
        d.mesh = meshes.sphere, d.model = Mat4::object(b.at, upright, float(m.beacon.bulb)), d.glow = 1.5f + 6 * b.strength, d.shadow = false;
        for (int i = 0; i < 3; i++) d.color[i] = b.color[i];
        scene.push_back(d);
    }
    for (const LitLamp& q : lamps_on(m)) {
        if (q.rule->bulb <= 0) continue;
        DrawItem d;
        const float at[3] = {float(q.at.x), float(q.at.y), float(q.at.z)};
        d.mesh = meshes.sphere, d.model = Mat4::object(at, upright, float(q.rule->bulb)), d.glow = 8, d.shadow = false;  // much brighter than white (small, far): glows around
        for (int i = 0; i < 3; i++) d.color[i] = 0.5f + 0.5f * q.rule->color[i];
        scene.push_back(d);
    }
}

Lighting build_lighting(const World& m, const float* near_to) {
    Lighting l;
    const Environment& a = m.environment;
    for (int i = 0; i < 3; i++) l.sky[i] = a.sky[i], l.fog[i] = a.fog[i];
    l.ambient_light = float(a.ambient_light), l.sun = float(a.sun);
    l.fog_start = float(a.fog_start), l.fog_end = float(a.fog_end);
    const auto tuned = [&](const Environment::Knob& k) {
        auto it = k.tunable.empty() ? m.tuning.end() : m.tuning.find(k.tunable);
        return float(it == m.tuning.end() || it->second.text ? k.value : it->second.number);
    };
    l.exposure = tuned(a.exposure), l.bloom = tuned(a.bloom), l.bloom_threshold = tuned(a.bloom_threshold);
    l.shadow_soft = tuned(a.shadow_soft), l.ao = tuned(a.ao), l.ao_size = tuned(a.ao_size), l.far_hills = tuned(a.far_hills), l.wet = tuned(a.wet), l.clouds = tuned(a.clouds), l.saturation = tuned(a.saturation), l.shafts = tuned(a.shafts);
    l.smooth = tuned(a.smooth), l.picture_scale = std::clamp(tuned(a.picture_scale), 1.0f, 2.0f);
    if (a.change.exists) {  // sky changing over time (e.g. dawn)
        const EnvironmentChange& x = a.change;
        float t = float((double(m.state.step) * STEP_SECONDS - x.from) / (x.to - x.from));
        t = t < 0 ? 0 : (t > 1 ? 1 : t);
        for (int i = 0; i < 3; i++) l.sky[i] += (x.sky[i] - l.sky[i]) * t, l.fog[i] += (x.fog[i] - l.fog[i]) * t;
        l.ambient_light += (float(x.ambient_light) - l.ambient_light) * t, l.sun += (float(x.sun) - l.sun) * t;
    }
    add_daylight(m, near_to, l);
    if (m.terrain.enabled) {  // the light from below takes the ground's color around the focus (the player)
        float at[3] = {0, 0, 0};
        light_position(m, m.terrain.focus, Vector3{0, 0, 0}, at);
        ground_color_around(m.terrain, at[0], at[2], 30, l.ground);
    }
    for (const Light& z : m.lights) {
        if (l.point_count >= 8) break;
        Lighting::Point& p = l.points[l.point_count];
        if (!light_position(m, z.object, z.pos, p.pos)) continue;  // objeto sumiu: a luz vai junto
        l.point_count++;
        for (int i = 0; i < 3; i++) p.color[i] = z.color[i];
        p.range = float(z.range), p.intensity = float(z.intensity) * strength(m, z.object, z.fuel, z.low_fuel);
        p.edge = float(z.edge);
    }
    for (const Trace& t : m.traces) {  // the flash of a shot
        if (t.light <= 0 || l.point_count >= 8 || m.state.step < t.born || m.state.step > t.until) continue;
        Lighting::Point& p = l.points[l.point_count++];
        p.pos[0] = float(t.from.x), p.pos[1] = float(t.from.y), p.pos[2] = float(t.from.z);
        for (int i = 0; i < 3; i++) p.color[i] = t.color[i];
        p.range = t.light, p.intensity = 0.7f, p.edge = 0;
    }
    if (const BeaconNow b = beacon_now(m); b.there) {
        const Beacon& f = m.beacon;
        l.has_beacon = true, l.beacon_is_lamp = !f.archetype.empty();
        for (int i = 0; i < 3; i++) l.beacon_pos[i] = b.at[i], l.beacon_dir[i] = b.way[i], l.beacon_color[i] = b.color[i];
        l.beacon_cos = std::cos(float(f.aperture)), l.beacon_range = float(f.range);
        l.beacon_intensity = float(f.intensity) * b.strength * strength(m, f.object, f.fuel, f.low_fuel);
        l.beacon_air = float(f.air) * std::clamp(1 - 1.6f * l.ambient_light, 0.0f, 1.0f);  // by day the beam drowns in the light
    }
    return l;
}
