#include "scene.h"
#include <cmath>
#include <cstdio>
#include <stdexcept>

std::vector<DrawItem> build_scene(const World& m, const SceneMeshes& meshes) {
    std::vector<DrawItem> scene;
    scene.reserve(m.state.objects.size());
    for (const Object& o : m.state.objects) {
        DrawItem d;
        d.mesh = o.shape == ShapeKind::sphere ? meshes.sphere : o.shape == ShapeKind::capsule ? meshes.capsule : meshes.cube;
        Vector3 p = m.physics.position(o.body);
        float pos[3] = {float(p.x), float(p.y), float(p.z)}, q[4];
        m.physics.rotation(o.body, q);
        d.model = Mat4::object(pos, q, float(o.half_height));
        if (o.shape == ShapeKind::box && (o.half_x > 0 || o.half_z > 0)) {  // a box with different sides
            Mat4 sides;
            sides.m[0] = float(o.half_x > 0 ? o.half_x : o.half_height), sides.m[5] = float(o.half_height);
            sides.m[10] = float(o.half_z > 0 ? o.half_z : o.half_height);
            d.model = Mat4::object(pos, q, 1) * sides;
        }
        for (int i = 0; i < 3; i++) d.color[i] = o.color[i];
        scene.push_back(d);
    }
    for (const Attachment& e : m.attachments) {  // pecas so de desenho, presas a um objeto (somem com ele)
        for (const Object& o : m.state.objects) {
            if (o.name != e.object) continue;
            DrawItem d;
            d.mesh = e.shape == ShapeKind::sphere ? meshes.sphere : meshes.cube;
            Vector3 p = m.physics.position(o.body);
            float pos[3] = {float(p.x + e.offset.x), float(p.y + e.offset.y), float(p.z + e.offset.z)};
            const float upright[4] = {0, 0, 0, 1};
            d.model = Mat4::object(pos, upright, float(e.size));
            for (int i = 0; i < 3; i++) d.color[i] = e.color[i];
            d.glow = float(e.glow);
            scene.push_back(d);
        }
    }
    for (const Indicator& ind : m.indicators)  // a ball over the head: the object's value picks its color
        for (const Object& o : m.state.objects) {
            auto v = o.values.find(ind.value);
            if (v == o.values.end() || v->second.text) continue;
            auto c = ind.colors.find(int(v->second.number));
            if (c == ind.colors.end()) continue;
            constexpr float FULL = 0.15f;
            float size = FULL;  // 'fill': a ball growing inside an empty one (someone noticing, little by little)
            bool shell = false;
            if (auto f = o.values.find(ind.fill); !ind.fill.empty() && f != o.values.end() && !f->second.text) {
                if (f->second.number <= 0) continue;
                size = FULL * float(0.15 + 0.85 * std::fmin(1.0, f->second.number)), shell = true;
            }
            const Vector3 p = m.physics.position(o.body);
            const float pos[3] = {float(p.x), float(p.y + o.half_height + ind.height), float(p.z)}, upright[4] = {0, 0, 0, 1};
            DrawItem d;
            d.mesh = meshes.sphere;
            d.model = Mat4::object(pos, upright, size);
            for (int i = 0; i < 3; i++) d.color[i] = c->second[size_t(i)];
            d.glow = 1;
            scene.push_back(d);
            if (shell)  // the empty ball: three rings of dots (a wire globe) the size of the full one
                for (int ring = 0; ring < 3; ring++)
                    for (int k = 0; k < 16; k++) {
                        const float a = float(k) * 6.2831853f / 16, u = FULL * std::cos(a), v = FULL * std::sin(a);
                        const float off[3][3] = {{u, v, 0}, {u, 0, v}, {0, u, v}};
                        const float at[3] = {pos[0] + off[ring][0], pos[1] + off[ring][1], pos[2] + off[ring][2]};
                        DrawItem dot = d;
                        dot.model = Mat4::object(at, upright, 0.012f);
                        scene.push_back(dot);
                    }
        }
    add_gizmos(m, meshes, scene);
    return scene;
}

namespace {
// Posicao de uma luz: a do objeto que ela segue ou a fixa. Devolve false se o objeto seguido sumiu.
bool light_position(const World& m, const std::string& object, const Vector3& fixed, float r[3]) {
    Vector3 p = fixed;
    bool found = object.empty();
    for (const Object& o : m.state.objects)
        if (!object.empty() && o.name == object) p = m.physics.position(o.body), found = true;
    r[0] = float(p.x), r[1] = float(p.y), r[2] = float(p.z);
    return found;
}
// Forca da luz pelo combustivel do objeto: 1 com folga, cai abaixo da reserva, 0 sem combustivel.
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
}  // namespace

Lighting build_lighting(const World& m) {
    Lighting l;
    const Environment& a = m.environment;
    for (int i = 0; i < 3; i++) l.sky[i] = a.sky[i], l.fog[i] = a.fog[i];
    l.ambient_light = float(a.ambient_light), l.sun = float(a.sun);
    l.fog_start = float(a.fog_start), l.fog_end = float(a.fog_end);
    if (a.change.exists) {  // ceu que muda com o tempo (ex.: amanhecer)
        const EnvironmentChange& x = a.change;
        float t = float((double(m.state.step) * STEP_SECONDS - x.from) / (x.to - x.from));
        t = t < 0 ? 0 : (t > 1 ? 1 : t);
        for (int i = 0; i < 3; i++) l.sky[i] += (x.sky[i] - l.sky[i]) * t, l.fog[i] += (x.fog[i] - l.fog[i]) * t;
        l.ambient_light += (float(x.ambient_light) - l.ambient_light) * t, l.sun += (float(x.sun) - l.sun) * t;
    }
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
    if (m.beacon.exists) {
        const Beacon& f = m.beacon;
        l.has_beacon = true;
        light_position(m, f.object, f.pos, l.beacon_pos);
        float angle = float(double(m.state.step) * STEP_SECONDS * f.yaw);
        float ci = std::cos(float(f.tilt));
        l.beacon_dir[0] = std::cos(angle) * ci, l.beacon_dir[1] = std::sin(float(f.tilt)), l.beacon_dir[2] = std::sin(angle) * ci;
        l.beacon_cos = std::cos(float(f.aperture)), l.beacon_range = float(f.range);
        for (int i = 0; i < 3; i++) l.beacon_color[i] = f.color[i];
        l.beacon_intensity = float(f.intensity) * strength(m, f.object, f.fuel, f.low_fuel);
    }
    return l;
}

Overlay build_overlay(const World& m, int width, int height, const View* view) {
    Overlay t;
    const float L = float(width), A = float(height), text_size = A * 0.035f;
    for (const Panel& p : m.panels) {
        double v = 0;
        std::string said;
        for (const Object& o : m.state.objects) {
            auto it = o.values.find(p.value);
            if (o.name == p.object && it != o.values.end() && it->second.text == p.text) v = it->second.number, said = it->second.str;
        }
        const float x = float(p.x) * L, y = float(p.y) * A, w = float(p.width) * L, h = text_size * 0.45f;
        const float frac = float(std::fmax(0.0, std::fmin(1.0, v / p.max_value)));
        Overlay::Text tx;
        tx.x = x, tx.y = y, tx.size = text_size, tx.text = m.strings(p.label) + (p.text ? (p.label.empty() ? "" : " ") + m.strings(said) : "");
        for (int i = 0; i < 3; i++) tx.color[i] = p.color[i];
        tx.color[3] = 0.9f;
        if (!p.text || !said.empty()) {  // a dark copy under it: read over the sky too
            Overlay::Text under = tx;
            under.x += text_size * 0.07f, under.y += text_size * 0.07f;
            under.color[0] = under.color[1] = under.color[2] = 0, under.color[3] = 0.75f;
            t.texts.push_back(under), t.texts.push_back(tx);
        }
        if (p.text) continue;
        Overlay::Rect background{x, y + text_size * 1.25f, w, h, {0, 0, 0, 0.55f}};
        Overlay::Rect full{x, y + text_size * 1.25f, w * frac, h, {p.color[0], p.color[1], p.color[2], 0.85f}};
        t.rects.push_back(background);
        t.rects.push_back(full);
    }
    if (view) add_hurt(m, width, height, *view, t);
    add_crosshair(m, width, height, t);
    return t;
}

std::unique_ptr<Game> new_match(const std::string& folder, std::string& error) {
    auto j = std::make_unique<Game>();
    try {
        load(*j, folder);
    } catch (const std::exception& e) {
        error = e.what();
        return nullptr;
    }
    return j;
}

std::string player_command(const PlayerInput& c, const View& v, bool& walking, double key_walk) {
    if (c.jump) return "jump";
    if (c.action) return "action";
    if (c.crouch) return "crouch";
    if (c.reload) return "reload";
    if (c.attack) return "attack";
    float forward = float(c.forward) - float(c.backward), side = float(c.right) - float(c.left);
    const bool analog = c.stick[0] != 0 || c.stick[1] != 0;
    if (analog) side = c.stick[0], forward = c.stick[1];
    if (forward == 0 && side == 0) {
        if (!walking) return "";
        walking = false;
        return "move 0 0";
    }
    walking = true;
    // Camera em (sin giro, cos giro) a partir do alvo: "frente" e o sentido oposto.
    float fx = -std::sin(v.yaw), fz = -std::cos(v.yaw), dx = std::cos(v.yaw), dz = -std::sin(v.yaw);
    float x = fx * forward + dx * side, z = fz * forward + dz * side;
    float n = std::sqrt(x * x + z * z);
    if (analog) n = std::fmax(n, 1.0f);  // keeps how far the stick goes (speed); keys: walking, or full with Shift
    else if (!c.run) n /= float(key_walk);
    char buf[64];
    std::snprintf(buf, sizeof buf, "move %.3f %.3f", x / n + 0.0f, z / n + 0.0f);  // + 0 tira o "-0"
    return buf;
}
