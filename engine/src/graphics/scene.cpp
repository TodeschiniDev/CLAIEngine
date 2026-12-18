#include "scene.h"
#include <algorithm>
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
    for (const Attachment& e : m.attachments) {  // draw-only pieces on an object (gone with it)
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
            d.glow = 1, d.shadow = false;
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
    return scene;
}

Overlay build_overlay(const World& m, int width, int height, const View* view) {
    Overlay t;
    if (view) {  // the test shapes, see-through
        float eye[3];
        view->eye(eye);
        add_gizmos(m, eye, t.veil);
    }
    const float L = float(width), A = float(height), text_size = A * 0.035f;
    for (const Icon& c : m.icons) {  // a picture chosen by the value: 0 to 1 in equal parts
        const Object* o = nullptr;
        for (const Object& k : m.state.objects) o = k.name == c.object ? &k : o;
        auto it = o ? o->values.find(c.value) : std::map<std::string, Value>::const_iterator{};
        if (!o || it == o->values.end() || it->second.text) continue;
        const size_t n = c.images.size(), i = std::min(n - 1, size_t(std::max(0.0, it->second.number) * double(n)));
        Overlay::Picture p;
        p.a = p.l = float(c.size) * A, p.x = float(c.x) * L, p.y = float(c.y) * A, p.file = c.images[i];
        if (i < c.colors.size()) p.color[0] = c.colors[i][0], p.color[1] = c.colors[i][1], p.color[2] = c.colors[i][2];
        t.pictures.push_back(p);
    }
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

std::unique_ptr<Game> new_match(const std::string& folder, std::string& error, const std::string& map, const std::string& base) {
    auto j = std::make_unique<Game>();
    try {
        load(*j, folder, map, base);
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
    if (c.thrown) return "throw";
    if (c.cover) return "cover";
    float forward = float(c.forward) - float(c.backward), side = float(c.right) - float(c.left);
    const bool analog = c.stick[0] != 0 || c.stick[1] != 0;
    if (analog) side = c.stick[0], forward = c.stick[1];
    if (forward == 0 && side == 0) {
        if (!walking) return "";
        walking = false;
        return "move 0 0";
    }
    walking = true;
    // Camera at (sin turn, cos turn) from the target: "forward" is the opposite way.
    float fx = -std::sin(v.yaw), fz = -std::cos(v.yaw), dx = std::cos(v.yaw), dz = -std::sin(v.yaw);
    float x = fx * forward + dx * side, z = fz * forward + dz * side;
    float n = std::sqrt(x * x + z * z);
    if (analog) n = std::fmax(n, 1.0f);  // keeps how far the stick goes (speed); keys: walking, or full with Shift
    else if (!c.run) n /= float(key_walk);
    char buf[64];
    std::snprintf(buf, sizeof buf, "move %.3f %.3f", x / n + 0.0f, z / n + 0.0f);  // + 0 tira o "-0"
    return buf;
}
