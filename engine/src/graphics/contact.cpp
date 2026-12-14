#include "contact.h"
#include "character_asset.h"
#include "collision_mesh.h"
#include "world.h"
#include <algorithm>
#include <cmath>

const char* const PART_NAMES[PARTS] = {"cabeca", "mao esq", "mao dir", "pe esq", "pe dir",
                                       "antebraco esq", "antebraco dir", "canela esq", "canela dir", "tronco e coxas"};

namespace {

const char* const PART_BONES[TRUNK] = {"Head", "LeftHand", "RightHand", "LeftFoot", "RightFoot",
                                       "LeftForeArm", "RightForeArm", "LeftLeg", "RightLeg"};

constexpr size_t ENOUGH = 400;  // vertices per part in the correction

float dot(const float a[3], const float b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// The one box of a still piece, in the world: center and half sides (its own axes turned by yaw).
bool one_box(const World& w, const Object& o, float center[3], float half[3]) {
    auto c = w.collisions.find(o.archetype);
    auto a = w.archetypes.find(o.archetype);
    if (c == w.collisions.end() || !c->second || c->second->boxes.size() != 6 || a == w.archetypes.end()) return false;
    const float* b = c->second->boxes.data();
    const float scale = float(a->second.scale), cy = float(std::cos(o.yaw)), sy = float(std::sin(o.yaw));
    const Vector3 p = w.physics.position(o.body);
    center[0] = float(p.x) + (b[0] * cy + b[2] * sy) * scale;
    center[1] = float(p.y - o.half_height) + b[1] * scale;
    center[2] = float(p.z) + (-b[0] * sy + b[2] * cy) * scale;
    for (int i = 0; i < 3; i++) half[i] = b[3 + i] * scale;
    return true;
}

void skinned(const CharacterAsset& c, const Animator& a, const Mat4& model, uint32_t v, float out[3]) {
    const SkinnedVertex& x = c.vertices[v];
    float p[3] = {0, 0, 0};
    for (int k = 0; k < 4; k++) {
        if (x.weights[k] <= 0) continue;
        const auto& m = a.skin()[x.joints[k]];
        for (size_t i = 0; i < 3; i++) p[i] += x.weights[k] * (m[i] * x.pos[0] + m[4 + i] * x.pos[1] + m[8 + i] * x.pos[2] + m[12 + i]);
    }
    for (int i = 0; i < 3; i++) out[i] = model.m[i] * p[0] + model.m[4 + i] * p[1] + model.m[8 + i] * p[2] + model.m[12 + i];
}

// What a part needs to leave by each side (m): the most any of its points needs. Enough = no point inside.
enum Side { NEAR, FAR, TOP, BOTTOM, LEFT, RIGHT, SIDES };
constexpr float NO_WAY = 50;  // m: not out by there
struct Exits {
    float need[SIDES] = {0, 0, 0, 0, 0, 0};
    bool inside() const { return need[NEAR] > 0; }
    float shortest() const { return *std::min_element(need, need + SIDES); }
    void join(const Exits& e) {
        for (int i = 0; i < SIDES; i++) need[i] = std::max(need[i], e.need[i]);
    }
};

const Block* around(const Slab& s, const float q[3]) {  // q: along ahead, height, along side
    for (const Block& b : s.blocks)
        if (q[0] > b.near && q[0] < b.far && q[1] > b.bottom && q[1] < b.top && q[2] > b.left && q[2] < b.right) return &b;
    return nullptr;
}

// From a point inside, how far to the open on that side, through as many touching boxes as there are.
float leave(const Slab& s, const float from[3], Side side) {
    static constexpr int AXIS[SIDES] = {0, 0, 1, 1, 2, 2};
    const int k = AXIS[side];
    float q[3] = {from[0], from[1], from[2]};
    for (int i = 0; i < 12; i++) {
        const Block* b = around(s, q);
        if (!b) return std::fabs(q[k] - from[k]);
        const float edge[SIDES] = {b->near, b->far, b->top, b->bottom, b->left, b->right};
        q[k] = edge[side] + (side == FAR || side == TOP || side == RIGHT ? 0.0005f : -0.0005f);
        if (std::fabs(q[k] - from[k]) > NO_WAY) break;
    }
    return NO_WAY;
}

Exits exits(const CharacterAsset& c, const Animator& a, const std::vector<uint32_t>& vertices, const Mat4& model, const Slab& s,
            size_t most = SIZE_MAX) {  // most: look at about that many vertices, evenly (faster, mm less exact)
    Exits e;
    const size_t step = std::max<size_t>(1, vertices.size() / most);
    for (size_t i = 0; i < vertices.size(); i += step) {
        float p[3];
        skinned(c, a, model, vertices[i], p);
        const float q[3] = {dot(p, s.ahead), p[1], dot(p, s.side)};
        if (q[0] <= s.near || q[0] >= s.far || q[1] >= s.top || !around(s, q)) continue;
        for (int k = 0; k < SIDES; k++) e.need[k] = std::max(e.need[k], leave(s, q, Side(k)));
    }
    return e;
}

// The way out (world): the shortest exit, shared with the others when they are about as short, so that a limb
// going round the edge does not jump from one to the other. 'crossed': how far the hips are past the middle of
// the piece (m): before it nothing leaves by the far face, after it nothing by the near one.
bool way_out(const Exits& e, const Slab& s, float crossed, float out[3]) {
    out[0] = out[1] = out[2] = 0;
    if (!e.inside()) return false;
    const float past = std::clamp(crossed / 0.3f + 0.5f, 0.0f, 1.0f);
    float weight[SIDES], all = 0;
    for (int k = 0; k < SIDES; k++) {
        weight[k] = e.need[k] >= NO_WAY ? 0 : 1 / std::pow(std::max(e.need[k], 0.001f), 4.0f);
        if (k == NEAR) weight[k] *= 1 - past;
        if (k == FAR) weight[k] *= past;
        all += weight[k];
    }
    if (all <= 0) return false;
    auto part = [&](Side k) { return weight[k] * e.need[k] / all; };
    const float along = part(FAR) - part(NEAR), across = part(RIGHT) - part(LEFT);
    for (int i = 0; i < 3; i++) out[i] = s.ahead[i] * along + s.side[i] * across;
    out[1] += part(TOP) - part(BOTTOM);
    const float length = std::sqrt(dot(out, out));
    if (length > MOST_PUSH)
        for (int i = 0; i < 3; i++) out[i] *= MOST_PUSH / length;
    return true;
}

// A world displacement in model space (the model only turns and scales evenly).
void to_model(const Mat4& model, const float d[3], float out[3]) {
    const float scale2 = model.m[0] * model.m[0] + model.m[1] * model.m[1] + model.m[2] * model.m[2];
    for (int c = 0; c < 3; c++) out[c] = (model.m[c * 4] * d[0] + model.m[c * 4 + 1] * d[1] + model.m[c * 4 + 2] * d[2]) / scale2;
}

}  // namespace

bool slab_of(const World& w, const std::string& piece, float yaw, Slab& out) {
    const Object* wall = nullptr;
    for (const Object& o : w.state.objects)
        if (o.name == piece) wall = &o;
    float at[3], half[3];
    if (!wall || !one_box(w, *wall, at, half)) return false;
    const int thin = half[0] < half[2] ? 0 : 2;
    const float cy = float(std::cos(wall->yaw)), sy = float(std::sin(wall->yaw));
    const float axis[2][3] = {{cy, 0, -sy}, {sy, 0, cy}};  // its x and z in the world
    const float face[3] = {std::sin(yaw), 0, std::cos(yaw)};
    const float sign = dot(axis[thin / 2], face) < 0 ? -1.0f : 1.0f;
    for (int i = 0; i < 3; i++) out.ahead[i] = axis[thin / 2][i] * sign, out.side[i] = axis[1 - thin / 2][i];
    const float middle = dot(at, out.ahead);
    out.near = middle - half[thin], out.far = middle + half[thin];
    out.top = at[1] + half[1], out.bottom = at[1] - half[1];
    out.spans.clear(), out.bodies.clear(), out.blocks.clear();
    for (const Object& o : w.state.objects) {  // the pieces in line with it are the same wall
        float c[3], h[3];
        if (std::fabs(o.yaw - wall->yaw) > 0.01 || !one_box(w, o, c, h)) continue;
        if (std::fabs(dot(c, out.ahead) - middle) > 0.02f || std::fabs(h[thin] - half[thin]) > 0.02f || std::fabs(c[1] + h[1] - out.top) > 0.05f) continue;
        const float z = dot(c, out.side);
        out.spans.push_back({z - h[2 - thin], z + h[2 - thin]});
        out.bodies.push_back(o.body);
        out.blocks.push_back({out.near, out.far, z - h[2 - thin], z + h[2 - thin], -1e6f, out.top});
    }
    return true;
}

bool piece_of(const World& w, const std::string& piece, float yaw, Slab& out) {
    if (slab_of(w, piece, yaw, out)) return true;
    const Object* it = nullptr;
    for (const Object& o : w.state.objects)
        if (o.name == piece) it = &o;
    if (!it) return false;
    // Its own two directions: 'ahead' is the one the character faces.
    const float cy = float(std::cos(it->yaw)), sy = float(std::sin(it->yaw)), face[3] = {std::sin(yaw), 0, std::cos(yaw)};
    const float x[3] = {cy, 0, -sy}, z[3] = {sy, 0, cy};
    const bool along_x = std::fabs(dot(x, face)) > std::fabs(dot(z, face));
    const float sign = dot(along_x ? x : z, face) < 0 ? -1.0f : 1.0f;
    for (int i = 0; i < 3; i++) out.ahead[i] = (along_x ? x : z)[i] * sign, out.side[i] = (along_x ? z : x)[i];
    auto add = [&](const Object& o, bool own) {
        auto c = w.collisions.find(o.archetype);
        auto a = w.archetypes.find(o.archetype);
        if (c == w.collisions.end() || !c->second || a == w.archetypes.end()) return;
        const Vector3 p = w.physics.position(o.body);
        const float scale = float(a->second.scale), base = float(p.y - o.half_height);
        const std::vector<float>& b = c->second->boxes;
        for (size_t i = 0; i + 5 < b.size(); i += 6) {
            const float at[3] = {float(p.x) + (b[i] * cy + b[i + 2] * sy) * scale, 0, float(p.z) + (b[i + 2] * cy - b[i] * sy) * scale};
            const float deep = b[i + (along_x ? 3 : 5)] * scale, wide = b[i + (along_x ? 5 : 3)] * scale;
            const float u = dot(at, out.ahead), v = dot(at, out.side), y = base + b[i + 1] * scale, tall = b[i + 4] * scale;
            if (deep < 0.03f) continue;  // glass
            out.blocks.push_back({u - deep, u + deep, v - wide, v + wide, y - tall < base + 0.1f ? -1e6f : y - tall, y + tall});
            if (!own) continue;
            out.near = std::min(out.near, u - deep), out.far = std::max(out.far, u + deep);
            out.top = std::max(out.top, y + tall), out.bottom = std::min(out.bottom, y - tall);
        }
        out.bodies.push_back(o.body);
    };
    out.spans.clear(), out.bodies.clear(), out.blocks.clear();
    out.near = out.bottom = 1e9f, out.far = out.top = -1e9f;
    add(*it, true);
    if (out.blocks.empty()) return false;
    const Vector3 here = w.physics.position(it->body);
    for (const Object& o : w.state.objects) {  // the pieces right beside it, in line
        if (&o == it || o.movable || std::fabs(o.yaw - it->yaw) > 0.01) continue;
        const Vector3 p = w.physics.position(o.body);
        const float d[3] = {float(p.x - here.x), 0, float(p.z - here.z)};
        if (std::fabs(dot(d, out.ahead)) > 0.02f || std::fabs(dot(d, out.side)) > 3 || std::fabs(p.y - here.y) > 0.6) continue;
        add(o, false);
    }
    return true;
}

bool corner(const Slab& a, const Slab& b) {
    constexpr float NEAR = 0.3f;
    if (std::fabs(a.top - b.top) > 0.05f) return false;
    for (const auto& [from, to] : b.spans)
        for (float end : {from, to}) {
            float p[3];
            for (int i = 0; i < 3; i++) p[i] = b.side[i] * end + b.ahead[i] * (b.near + b.far) / 2;
            const float across = dot(p, a.ahead), along = dot(p, a.side);
            if (across < a.near - NEAR || across > a.far + NEAR) continue;
            for (const auto& [u, v] : a.spans)
                if (along > u - NEAR && along < v + NEAR) return true;
        }
    return false;
}

void find_parts(const CharacterAsset& c, const Animator& a, BodyParts& out) {
    int bones[TRUNK];
    for (int p = 0; p < TRUNK; p++) bones[p] = a.find_joint(PART_BONES[p]);
    for (uint32_t v = 0; v < c.vertices.size(); v++) {
        const SkinnedVertex& x = c.vertices[v];
        const size_t most = size_t(std::max_element(x.weights, x.weights + 4) - x.weights);
        int part = TRUNK;
        for (int j = c.skin_joint[x.joints[most]]; j >= 0 && part == TRUNK; j = a.parent(j))
            for (int p = 0; p < TRUNK; p++)
                if (bones[p] == j) part = p;
        out.vertices[part].push_back(v);
    }
    out.ready = true;
}

void depths(const CharacterAsset& c, const Animator& a, const BodyParts& parts, const Mat4& model, const Slab& s, float out[PARTS]) {
    for (int p = 0; p < PARTS; p++) {
        out[p] = exits(c, a, parts.vertices[p], model, s).shortest();
    }
}

float distance(const CharacterAsset& c, const Animator& a, const BodyParts& parts, Part part, const Mat4& model, const Slab& s) {
    float best = 1e9f;
    for (uint32_t v : parts.vertices[part]) {
        float p[3];
        skinned(c, a, model, v, p);
        const float u = dot(p, s.ahead), z = dot(p, s.side);
        for (const Block& b : s.blocks)
            best = std::min(best, std::hypot(std::max({0.0f, b.near - u, u - b.far}), std::max({0.0f, b.bottom - p[1], p[1] - b.top}), std::max({0.0f, b.left - z, z - b.right})));
    }
    return best;
}

void keep_out(const CharacterAsset& c, Animator& a, const BodyParts& parts, Mat4& model, const Slab& s) {
    const int hips = a.find_joint("Hips");
    if (hips < 0) return;
    const auto h = a.joint(hips);
    float at[3], push[3], local[3];
    for (int i = 0; i < 3; i++) at[i] = model.m[i] * h[12] + model.m[4 + i] * h[13] + model.m[8 + i] * h[14] + model.m[12 + i];
    const float crossed = dot(at, s.ahead) - (s.near + s.far) / 2;
    // First the whole body, by what the trunk, thighs and shins need: bending limbs cannot fix that.
    Exits body;
    for (int p : {TRUNK, LEFT_SHIN, RIGHT_SHIN}) body.join(exits(c, a, parts.vertices[p], model, s, ENOUGH));
    if (way_out(body, s, crossed, push))
        for (int i = 0; i < 3; i++) model.m[12 + i] += push[i];

    // Then each limb: where the clip puts it, plus its way out (kept even when the back leans for the head).
    int joint[5];
    float target[5][3], turn[5][4];
    for (int p = HEAD; p <= RIGHT_FOOT; p++) {
        if ((joint[p] = a.find_joint(PART_BONES[p])) < 0) return;
        const auto m = a.joint(joint[p]);
        a.rotation(joint[p], turn[p]);
        for (int i = 0; i < 3; i++) target[p][i] = m[size_t(12 + i)];
    }
    for (int pass = 0; pass < 2; pass++) {  // the second takes what the first left (round an edge)
        bool moved[5];
        for (int p = HEAD; p <= RIGHT_FOOT; p++) {
            moved[p] = way_out(exits(c, a, parts.vertices[p], model, s, ENOUGH), s, crossed, push);
            to_model(model, push, local);
            for (int i = 0; i < 3; i++) target[p][i] += local[i];
        }
        if (moved[HEAD]) a.lean(joint[HEAD], target[HEAD], turn[HEAD]);
        for (int p = LEFT_HAND; p <= RIGHT_FOOT; p++)
            if (moved[p] || (moved[HEAD] && p <= RIGHT_HAND)) a.reach(joint[p], target[p]), a.set_rotation(joint[p], turn[p]);
    }
}
