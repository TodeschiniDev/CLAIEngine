// Animated characters: loads each animated archetype once (mesh, texture, clips, held item) and keeps one
// Animator per object, choosing the clip from the body's motion. Time comes from the simulation steps (plus
// the smoothing fraction), so photos at the same step look the same.
#include "puppets.h"
#include <cstdio>
#include "animator.h"
#include "character_asset.h"
#include "drawer.h"
#include "locomotion.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>

namespace {

const float STILL = 0.4f;    // m/s: slower than this counts as standing
const float TURN = 12;        // how fast the model turns to face where it moves (per second)
const float PI = 3.14159265f;

Mat4 from_columns(const std::array<float, 16>& a) {
    Mat4 m;
    std::copy(a.begin(), a.end(), m.m);
    return m;
}

// Turn in degrees (x, then y, then z) and offset, as a matrix.
Mat4 turn_matrix(const double degrees[3]) {
    auto axis = [](int i, double d) {
        float q[4] = {0, 0, 0, 1};
        const float half = float(d) * PI / 360;
        q[i] = std::sin(half), q[3] = std::cos(half);
        const float zero[3] = {0, 0, 0};
        return Mat4::object(zero, q, 1);
    };
    return axis(2, degrees[2]) * axis(1, degrees[1]) * axis(0, degrees[0]);
}

// Rotation part, inverted (transposed); no translation.
Mat4 transposed(const Mat4& m) {
    Mat4 r;
    for (int c = 0; c < 3; c++)
        for (int l = 0; l < 3; l++) r.m[c * 4 + l] = m.m[l * 4 + c];
    return r;
}

Mat4 offset_matrix(const HeldItem& h) {
    const float zero[3] = {0, 0, 0}, none[4] = {0, 0, 0, 1};
    Mat4 m = turn_matrix(h.turn) * Mat4::object(zero, none, float(h.scale));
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
    Locomotion locomotion;
    ClipTable clips;  // its clips, speeds already in m/s for its size
    int hand = -1, support = -1;
    float yaw = 0, air = 0;
    bool seen = false;
    Mat4 model;  // where it was drawn last (for limbs())
};

// Point p (item space) through matrix m.
void apply(const Mat4& m, const double p[3], float out[3]) {
    for (int i = 0; i < 3; i++)
        out[i] = m.m[i] * float(p[0]) + m.m[4 + i] * float(p[1]) + m.m[8 + i] * float(p[2]) + m.m[12 + i];
}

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
            else if (!c->colors.rgba.empty()) k.texture = video.upload_texture(c->colors);  // the materials' colors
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
};

Puppets::Puppets(std::string assets_folder) : d(std::make_unique<Impl>()) { d->folder = std::move(assets_folder); }
Puppets::~Puppets() = default;

void Puppets::reset() { d->bodies.clear(), d->last_time = -1; }

bool Puppets::joint_at(const std::string& object, const std::string& joint, float out[3]) const {
    auto it = d->bodies.find(object);
    if (it == d->bodies.end() || !it->second.anim) return false;
    const int j = it->second.anim->find_joint(joint);
    if (j < 0) return false;
    const std::array<float, 16> c = it->second.anim->joint(j);
    const double at[3] = {c[12], c[13], c[14]};
    apply(it->second.model, at, out);
    return true;
}

std::string Puppets::limbs(const std::string& object) const {
    auto it = d->bodies.find(object);
    if (it == d->bodies.end() || !it->second.anim) return "";
    const Body& b = it->second;
    char line[96];
    std::snprintf(line, sizeof line, "giro do modelo %.0f graus;", b.yaw * 57.2958f);
    std::string r = line;
    for (const char* name : {"Hips", "LeftHand", "RightHand", "LeftFoot", "RightFoot", "Head"}) {
        const int j = b.anim->find_joint(name);
        if (j < 0) continue;
        const std::array<float, 16> c = b.anim->joint(j);
        const double at[3] = {c[12], c[13], c[14]};
        float out[3];
        apply(b.model, at, out);
        std::snprintf(line, sizeof line, " %s %.2f %.2f %.2f;", name, out[0], out[1], out[2]);
        r += line;
    }
    return r;
}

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
        const float fit = k.asset->height > 0.01f ? float(2 * o.half_height) / k.asset->height : 1;  // model as tall as the capsule
        if (b.clips.empty())
            for (const auto& [state, file] : a->second.animations) {
                auto measured = k.asset->clip_speed.find(state);
                const float speed = measured == k.asset->clip_speed.end() ? 0 : measured->second;
                b.clips[state] = ClipInfo{b.anim->length(state), speed * fit * float(a->second.scale), file.loop, float(file.from)};
            }
        const Vector3 v = w.physics.velocity(o.body);
        const float speed = float(std::sqrt(v.x * v.x + v.z * v.z));
        b.air = w.physics.grounded(o.body, o.half_height) ? 0 : b.air + dt;
        auto facing = o.values.find("facing");  // standing still, the game may say where it looks (radians, 0 = +z)
        const bool told = speed <= STILL && facing != o.values.end() && !facing->second.text;
        if (speed > STILL || told) {  // face where it moves (or where the game says), turning smoothly
            const float aim = told ? float(facing->second.number) : std::atan2(float(v.x), float(v.z));
            float diff = aim - b.yaw;
            while (diff > PI) diff -= 2 * PI;
            while (diff < -PI) diff += 2 * PI;
            b.yaw += diff * std::min(1.0f, dt * TURN);
        }
        // Holding its item (unless the game set "armed" to 0): its armed clips, or else the upper body holds it
        // over the legs' clip.
        auto armed_value = o.values.find("armed");
        const bool armed = !a->second.hold.visual.empty() &&
                           (armed_value == o.values.end() || armed_value->second.text || armed_value->second.number != 0);
        auto text = [&](const char* name) {
            auto it = o.values.find(name);
            return it != o.values.end() && it->second.text ? it->second.str : std::string();
        };
        auto pose_rate = o.values.find("pose_rate");
        const float rate = pose_rate != o.values.end() && !pose_rate->second.text ? float(pose_rate->second.number) : 1.0f;
        const ClipChoice choice = b.locomotion.choose(a->second, b.clips, Motion{speed, float(v.y), b.air, b.air > 0 ? float(w.physics.ground_gap(o.body, o.half_height, 2)) : 0.0f, dt, armed, text("stance"), text("pose"), rate});
        b.anim->play(choice.clip, choice.loop, 0.2f, choice.from);
        if (armed && choice.clip.rfind("armed_", 0) != 0 && b.clips.count("armed"))
            b.anim->upper_body("armed", a->second.armed_from, b.clips["armed"].loop);
        else b.anim->upper_body("", "", false);
        if (auto at = o.values.find("pose_time"); !text("pose").empty() && at != o.values.end() && !at->second.text) {
            // The game says how far into its pose it is (clip seconds): exact frame, also when going back in time.
            const float p = float(at->second.number);
            b.anim->hold(choice.from + p, p / 0.25f);
            b.anim->update(0, choice.rate);
        } else {
            b.anim->update(dt, choice.rate);
        }

        // The item's frame from the hands, and the support hand pulled onto its place on the item.
        const HeldItem& hold = a->second.hold;
        const float zero[3] = {0, 0, 0}, none[4] = {0, 0, 0, 1};
        const Mat4 unfit = Mat4::object(zero, none, 1 / fit);  // the item keeps its own size in meters
        Mat4 item;
        if (armed && b.hand >= 0) {
            const Mat4 frame = b.support >= 0 ? two_handed(b.anim->joint(b.hand), b.anim->joint(b.support))
                                              : from_columns(b.anim->joint(b.hand));
            item = frame * unfit * offset_matrix(hold);
            if (b.support >= 0 && hold.has_support_at) {
                float target[3];
                apply(item, hold.support_at, target);
                // The hand keeps the clip's angle, turned by support_turn about the item's own axes.
                const Mat4 axes = frame * turn_matrix(hold.turn);  // the item's axes, no scale
                const Mat4 turn = axes * turn_matrix(hold.support_turn) * transposed(axes);
                std::array<float, 16> columns;
                std::copy(std::begin(turn.m), std::end(turn.m), columns.begin());
                b.anim->grip(b.support, target, columns);
            }
        }

        const Vector3 p = smooth ? smooth->position(w, o) : w.physics.position(o.body);
        const float base[3] = {float(p.x), float(p.y - o.half_height), float(p.z)};
        const float q[4] = {0, std::sin(b.yaw / 2), 0, std::cos(b.yaw / 2)};
        SkinnedItem it;
        it.mesh = k.mesh, it.texture = k.texture, it.bones = b.anim->skin();
        it.model = b.model = Mat4::object(base, q, fit * float(a->second.scale));
        characters.push_back(std::move(it));
        scene[i].mesh = -1;  // hide the blockout
        if (armed && k.held_mesh >= 0 && b.hand >= 0) {
            DrawItem held;
            held.mesh = k.held_mesh;
            held.model = characters.back().model * item;
            scene.push_back(held);
        }
    }
    for (auto it = d->bodies.begin(); it != d->bodies.end();) it = it->second.seen ? std::next(it) : d->bodies.erase(it);
}
