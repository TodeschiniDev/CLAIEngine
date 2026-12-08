// Animated characters: loads each animated archetype once (mesh, texture, clips, held item) and keeps one
// Animator per object, choosing the clip from the body's motion. Time comes from the simulation steps (plus
// the smoothing fraction), so photos at the same step look the same.
#include "puppets.h"
#include "animator.h"
#include "character_asset.h"
#include "drawer.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>

namespace {

const float STILL = 0.4f;    // m/s: slower than this counts as standing
// In the air: a jump (going up) shows the jump clip at once; a fall only after a while (bumps on a slope do not count).
const float JUMP_TIME = 0.05f, FALL_TIME = 0.25f;
const float GRAVITY = 9.81f;
const float TURN = 12;        // how fast the model turns to face where it moves (per second)
const float PI = 3.14159265f;

Mat4 from_columns(const std::array<float, 16>& a) {
    Mat4 m;
    std::copy(a.begin(), a.end(), m.m);
    return m;
}

// Turn in degrees (x, then y, then z) and offset, as a matrix.
Mat4 offset_matrix(const HeldItem& h) {
    auto axis = [](int i, double degrees) {
        float q[4] = {0, 0, 0, 1};
        const float half = float(degrees) * PI / 360;
        q[i] = std::sin(half), q[3] = std::cos(half);
        const float zero[3] = {0, 0, 0};
        return Mat4::object(zero, q, 1);
    };
    const float zero[3] = {0, 0, 0}, none[4] = {0, 0, 0, 1};
    Mat4 m = axis(2, h.turn[2]) * axis(1, h.turn[1]) * axis(0, h.turn[0]) * Mat4::object(zero, none, float(h.scale));
    m.m[12] = float(h.offset[0]), m.m[13] = float(h.offset[1]), m.m[14] = float(h.offset[2]);
    return m;
}

// Frame of a two-handed item (model space): at the holding hand, forward (z) toward the other hand, top (y) up.
Mat4 two_handed(const std::array<float, 16>& hand, const std::array<float, 16>& other) {
    float z[3] = {other[12] - hand[12], other[13] - hand[13], other[14] - hand[14]};
    float n = std::sqrt(z[0] * z[0] + z[1] * z[1] + z[2] * z[2]);
    if (n < 1e-5f) return from_columns(hand);
    for (float& c : z) c /= n;
    float x[3] = {z[2], 0, -z[0]};  // up x forward
    n = std::sqrt(x[0] * x[0] + x[2] * x[2]);
    if (n < 1e-5f) return from_columns(hand);  // pointing straight up or down
    x[0] /= n, x[2] /= n;
    const float y[3] = {z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0]};
    Mat4 m;
    for (int i = 0; i < 3; i++) m.m[i] = x[i], m.m[4 + i] = y[i], m.m[8 + i] = z[i], m.m[12 + i] = hand[size_t(12 + i)];
    return m;
}

struct Kind {
    std::unique_ptr<CharacterAsset> asset;
    int mesh = -1, texture = -1, held_mesh = -1;
};

struct Body {
    std::unique_ptr<Animator> anim;
    int hand = -1, support = -1;
    float yaw = 0, air = 0;
    float jump_rate = 1;  // the jump clip stretched to last until the landing
    bool seen = false;
};

}  // namespace

struct Puppets::Impl {
    std::string folder;
    std::map<std::string, Kind> kinds;  // archetype -> loaded art (asset empty = not usable)
    std::map<std::string, Body> bodies;  // object name -> its puppet
    double last_time = -1;

    Kind& kind(Video& video, const Archetype& a, std::string& notes) {
        auto it = kinds.find(a.name);
        if (it != kinds.end()) return it->second;
        Kind& k = kinds[a.name];
        const std::string model = folder + "/" + a.visual;
        if (!std::filesystem::exists(model)) return k;
        try {
            auto c = std::make_unique<CharacterAsset>(load_character(model));
            for (const auto& [state, clip] : a.animations) load_clip(*c, state, folder + "/" + clip.file);
            k.mesh = video.upload_skinned(c->vertices, c->indices);
            if (!a.texture.empty()) k.texture = video.upload_texture(read_png(folder + "/" + a.texture));
            if (!a.hold.visual.empty()) {
                const std::string palette = a.hold.texture.empty() ? "" : folder + "/" + a.hold.texture;
                k.held_mesh = video.upload(load_fbx_static(folder + "/" + a.hold.visual, palette));
            }
            k.asset = std::move(c);
        } catch (const std::exception& e) {
            notes += std::string("personagem nao usado (fica a blocagem): ") + e.what() + "\n";
        }
        return k;
    }

    // Clip for what the body does now, and the playback rate.
    static std::pair<std::string, float> choose(const Archetype& a, const Kind& k, float speed, const Body& b, float up) {
        auto has = [&](const char* s) { return k.asset->clips.count(s) > 0; };
        if ((b.air > FALL_TIME || (b.air > JUMP_TIME && up > 1)) && has("jump")) return {"jump", b.jump_rate};
        if (speed < STILL || (!has("walk") && !has("run"))) return {"idle", 1.0f};
        const bool run = has("run") && (!has("walk") || speed > float(a.walk_speed + a.run_speed) / 2);
        const float ref = float(run ? a.run_speed : a.walk_speed);
        return {run ? "run" : "walk", std::clamp(speed / std::max(ref, 0.1f), 0.6f, 1.6f)};
    }
};

Puppets::Puppets(std::string assets_folder) : d(std::make_unique<Impl>()) { d->folder = std::move(assets_folder); }
Puppets::~Puppets() = default;

void Puppets::reset() { d->bodies.clear(), d->last_time = -1; }

std::string Puppets::playing(const std::string& object) const {
    auto it = d->bodies.find(object);
    return it == d->bodies.end() ? "" : it->second.anim->playing();
}

void Puppets::update(Video& video, const World& w, const Smoothing* smooth, std::vector<DrawItem>& scene) {
    characters.clear();
    const double now = (double(w.state.step) + (smooth ? smooth->alpha : 1)) / 60;
    const float dt = d->last_time < 0 ? 0 : float(std::clamp(now - d->last_time, 0.0, 0.1));  // rewind: 0
    d->last_time = now;
    for (auto& [name, b] : d->bodies) b.seen = false;
    for (size_t i = 0; i < w.state.objects.size() && i < scene.size(); i++) {
        const Object& o = w.state.objects[i];
        auto a = w.archetypes.find(o.archetype);
        if (o.archetype.empty() || a == w.archetypes.end() || a->second.animations.empty()) continue;
        Kind& k = d->kind(video, a->second, notes);
        if (!k.asset) continue;
        Body& b = d->bodies[o.name];
        if (!b.anim) {
            b.anim = std::make_unique<Animator>(*k.asset);
            b.hand = b.anim->find_joint(a->second.hold.bone);
            b.support = a->second.hold.support.empty() ? -1 : b.anim->find_joint(a->second.hold.support);
        }
        b.seen = true;
        const Vector3 v = w.physics.velocity(o.body);
        const float speed = float(std::sqrt(v.x * v.x + v.z * v.z));
        b.air = w.physics.grounded(o.body, o.half_height) ? 0 : b.air + dt;
        if (speed > STILL) {  // face where it moves, turning smoothly
            float diff = std::atan2(float(v.x), float(v.z)) - b.yaw;
            while (diff > PI) diff -= 2 * PI;
            while (diff < -PI) diff += 2 * PI;
            b.yaw += diff * std::min(1.0f, dt * TURN);
        }
        const auto [clip, rate] = Impl::choose(a->second, k, speed, b, float(v.y));
        if (clip == "jump" && b.anim->playing() != "jump") {  // starts now: last until the landing (flat ground)
            const float left = v.y > 0 ? 2 * float(v.y) / GRAVITY : 0.4f;
            b.jump_rate = std::clamp(b.anim->length("jump") / left, 0.3f, 1.5f);
        }
        auto spec = a->second.animations.find(clip);
        b.anim->play(clip, spec == a->second.animations.end() || spec->second.loop);
        // Holding its item (unless the game set "armed" to 0): the upper body holds it over the legs' clip.
        auto armed_value = o.values.find("armed");
        const bool armed = !a->second.hold.visual.empty() &&
                           (armed_value == o.values.end() || armed_value->second.text || armed_value->second.number != 0);
        auto upper = a->second.animations.find("armed");
        if (armed && upper != a->second.animations.end()) b.anim->upper_body("armed", a->second.armed_from, upper->second.loop);
        else b.anim->upper_body("", "", false);
        b.anim->update(dt, clip == "jump" ? b.jump_rate : rate);

        const Vector3 p = smooth ? smooth->position(w, o) : w.physics.position(o.body);
        const float base[3] = {float(p.x), float(p.y - o.half_height), float(p.z)};
        const float q[4] = {0, std::sin(b.yaw / 2), 0, std::cos(b.yaw / 2)};
        SkinnedItem it;
        it.mesh = k.mesh, it.texture = k.texture, it.bones = b.anim->skin();
        const float fit = k.asset->height > 0.01f ? float(2 * o.half_height) / k.asset->height : 1;  // model as tall as the capsule
        it.model = Mat4::object(base, q, fit * float(a->second.scale));
        characters.push_back(std::move(it));
        scene[i].mesh = -1;  // hide the blockout
        if (armed && k.held_mesh >= 0 && b.hand >= 0) {
            DrawItem held;
            held.mesh = k.held_mesh;
            const float zero[3] = {0, 0, 0}, none[4] = {0, 0, 0, 1};
            const Mat4 unfit = Mat4::object(zero, none, 1 / fit);  // the item keeps its own size in meters
            const Mat4 frame = b.support >= 0 ? two_handed(b.anim->joint(b.hand), b.anim->joint(b.support))
                                              : from_columns(b.anim->joint(b.hand));
            held.model = characters.back().model * frame * unfit * offset_matrix(a->second.hold);
            scene.push_back(held);
        }
    }
    for (auto it = d->bodies.begin(); it != d->bodies.end();) it = it->second.seen ? std::next(it) : d->bodies.erase(it);
}
