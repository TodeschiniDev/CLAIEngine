// Animated characters: loads each animated archetype once (mesh, texture, clips, held item) and keeps one
// Animator per object, choosing the clip from the body's motion. Time comes from the simulation steps (plus
// the smoothing fraction), so photos at the same step look the same.
#include "puppets_internal.h"
#include <cstdio>
#include "drawer.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>

using namespace puppets_detail;

namespace {

const float STILL = 0.4f;    // m/s: slower than this counts as standing
const float TURN = 12;        // how fast the model turns to face where it moves (per second)
const float PI = 3.14159265f;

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

}  // namespace

Kind& Puppets::Impl::kind(Video& video, const Archetype& a, std::string& notes) {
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
        if (!a.texture.empty()) {  // X.png: X_N.png, X_R.png beside it
            const std::filesystem::path image = folder + "/" + a.texture;
            auto map = [&](const char* end) {
                const std::filesystem::path p = image.parent_path() / (image.stem().string() + end + image.extension().string());
                return std::filesystem::exists(p) ? video.upload_texture(read_png(p.string())) : -1;
            };
            k.normal_map = map("_N"), k.rough_map = map("_R");
        }
        const Animator bones(*c);
        for (const WornItem& item : a.wear) {
            const int joint = bones.find_joint(item.bone);
            const auto at = std::find(c->skin_joint.begin(), c->skin_joint.end(), joint);
            k.worn_on.push_back(joint < 0 || at == c->skin_joint.end() ? -1 : int(at - c->skin_joint.begin()));
            if (k.worn_on.back() < 0) notes += "personagem " + a.name + ": sem o osso " + item.bone + " (wear), " + item.piece + " nao aparece\n";
        }
        if (!a.hold.visual.empty()) {
            const std::string palette = a.hold.texture.empty() ? "" : folder + "/" + a.hold.texture;
            const auto item = load_fbx_static(folder + "/" + a.hold.visual, palette);
            k.held_mesh = video.upload(item);
            find_tip(item, offset_matrix(a.hold), k.tip);
        }
        k.asset = std::move(c);
    } catch (const std::exception& e) {
        notes += std::string("personagem nao usado (fica a blocagem): ") + e.what() + "\n";
    }
    return k;
}

Puppets::Puppets(std::string assets_folder) : d(std::make_unique<Impl>()) { d->folder = std::move(assets_folder); }
Puppets::~Puppets() = default;

void Puppets::reset() { d->bodies.clear(), d->last_time = -1; }

std::string Puppets::playing(const std::string& object) const {
    auto it = d->bodies.find(object);
    return it == d->bodies.end() ? "" : it->second.anim->playing();
}

void Puppets::update(Video& video, const World& w, const Smoothing* smooth, std::vector<DrawItem>& scene) {
    characters.clear(), worn.clear();
    const double now = (double(w.state.step) + (smooth ? smooth->alpha : 1)) / 60;
    const float dt = d->last_time < 0 ? 0 : float(std::clamp(now - d->last_time, 0.0, 0.1));  // rewind: 0
    d->last_time = now;
    for (auto& [name, b] : d->bodies) b.seen = b.tipped = false;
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
        auto pitch = o.values.find("aim_pitch");  // aiming (radians up): faces "facing" also while it walks
        const bool aiming = pitch != o.values.end() && !pitch->second.text;
        auto held = o.values.find("hold_facing");  // the game keeps it turned while it moves (back to a wall): sideways clips
        const bool keep = aiming || (held != o.values.end() && !held->second.text && held->second.number != 0);
        const bool told = (speed <= STILL || keep) && facing != o.values.end() && !facing->second.text;
        if (speed > STILL || told) {  // face where it moves (or where the game says), turning smoothly
            const float aim = told ? float(facing->second.number) : std::atan2(float(v.x), float(v.z));
            float diff = aim - b.yaw;
            while (diff > PI) diff -= 2 * PI;
            while (diff < -PI) diff += 2 * PI;
            b.yaw += diff * std::min(1.0f, dt * (aiming ? 2 * TURN : TURN));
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
        const ClipChoice choice = b.locomotion.choose(a->second, b.clips, Motion{speed, float(v.y), b.air, b.air > 0 ? float(w.physics.ground_gap(o.body, o.half_height, 2)) : 0.0f, dt, armed, text("stance"), text("pose"), rate, keep,
                   std::atan2(float(v.z) * std::sin(b.yaw) - float(v.x) * std::cos(b.yaw), float(v.x) * std::sin(b.yaw) + float(v.z) * std::cos(b.yaw))});
        b.anim->play(choice.clip, choice.loop, 0.2f, choice.from);
        // "upper": a pose for the upper body over the legs' clip (aiming, reloading).
        const std::string upper = text("pose").empty() ? text("upper") : "";
        if (armed && b.clips.count(upper)) b.anim->upper_body(upper, a->second.armed_from, b.clips[upper].loop, 0.15f);
        else if (armed && choice.clip.rfind("armed_", 0) != 0 && b.clips.count("armed"))
            b.anim->upper_body("armed", a->second.armed_from, b.clips["armed"].loop);
        else if (auto own = a->second.animations.find(choice.clip); own != a->second.animations.end() && b.clips.count(own->second.arms))
            b.anim->upper_body(own->second.arms, own->second.arms_from, b.clips[own->second.arms].loop, 0.25f,
                                 own->second.arms_still ? Animator::Pace::still : Animator::Pace::legs, float(own->second.arms_phase));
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
        auto one = o.values.find("one_hand");  // 1: the other hand is off the item (reloading)
        const bool both = b.support >= 0 && (one == o.values.end() || one->second.number == 0);
        b.aim = std::clamp(b.aim + (aiming && both && armed ? dt : -dt) * 7, 0.0f, 1.0f);
        auto recoil = o.values.find("recoil");  // 0 to 1: the gun jumps with a shot (the sim's aim does not)
        const float jump = recoil == o.values.end() || recoil->second.text ? 0 : float(recoil->second.number) * 0.07f;
        if (aiming && both) raise_gun(*b.anim, b.hand, b.support, float(pitch->second.number) + jump, b.aim);
        if (armed && b.hand >= 0) {
            const Mat4 frame = b.support >= 0 && !both ? from_columns(b.anim->joint(b.hand)) * b.in_hand
                               : b.support >= 0 ? two_handed(b.anim->joint(b.hand), b.anim->joint(b.support))
                                              : from_columns(b.anim->joint(b.hand));
            item = frame * unfit * offset_matrix(hold);
            if (both) b.in_hand = inverse(from_columns(b.anim->joint(b.hand))) * frame;
            if (both && hold.has_support_at) {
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
        b.model = Mat4::object(base, q, fit * float(a->second.scale));
        // "keep_out": the piece this pose goes over; hands, feet and head are kept out of it (view RAW_POSES: as the clip).
        Slab slab;
        auto raw = w.views.find("RAW_POSES");
        if (const std::string piece = text("keep_out"); !piece.empty() && (raw == w.views.end() || !raw->second) && piece_of(w, piece, b.yaw, slab)) {
            if (!k.parts.ready) find_parts(*k.asset, *b.anim, k.parts);
            keep_out(*k.asset, *b.anim, k.parts, b.model, slab);
        }
        SkinnedItem it;
        it.mesh = k.mesh, it.texture = k.texture, it.normal_map = k.normal_map, it.rough_map = k.rough_map, it.bones = b.anim->skin();
        it.model = b.model, it.ghost = scene[i].ghost;
        for (size_t n = 0; n < k.worn_on.size() && n < a->second.wear.size(); n++)  // moves as skin that follows that bone alone
            if (k.worn_on[n] >= 0) worn.push_back({a->second.wear[n].piece, b.model * from_columns(it.bones[size_t(k.worn_on[n])]), it.ghost});
        for (const WornItem& item : a->second.wear) {
            if (!item.hides) continue;
            const int root = b.anim->find_joint(item.bone);
            for (size_t n = 0; root >= 0 && n < it.bones.size(); n++) {
                int j = k.asset->skin_joint[n];
                while (j >= 0 && j != root) j = b.anim->parent(j);
                if (j < 0) continue;
                const std::array<float, 16> at = b.anim->joint(root);  // shrunk into the joint
                for (int c = 0; c < 16; c++)
                    if (c % 4 < 3) it.bones[n][size_t(c)] = it.bones[n][size_t(c)] * 0.001f + (c >= 12 ? at[size_t(c)] * 0.999f : 0);
            }
        }
        characters.push_back(std::move(it));
        scene[i].mesh = -1;  // hide the blockout
        if (armed && k.held_mesh >= 0 && b.hand >= 0) {
            DrawItem held;
            held.mesh = k.held_mesh, held.ghost = characters.back().ghost;
            held.model = characters.back().model * item;
            scene.push_back(held);
            apply(held.model, k.tip, b.tip);
            b.tipped = true;
        }
    }
    for (auto it = d->bodies.begin(); it != d->bodies.end();) it = it->second.seen ? std::next(it) : d->bodies.erase(it);
}
