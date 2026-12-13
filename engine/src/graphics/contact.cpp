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

// What a part needs to leave by the near face, the top or the far face (m; all 0 = outside).
struct Exits { float near = 0, top = 0, far = 0; };

Exits exits(const CharacterAsset& c, const Animator& a, const std::vector<uint32_t>& vertices, const Mat4& model, const Slab& s,
            size_t most = SIZE_MAX) {  // most: look at about that many vertices, evenly (faster, mm less exact)
    Exits e;
    const size_t step = std::max<size_t>(1, vertices.size() / most);
    for (size_t i = 0; i < vertices.size(); i += step) {
        const uint32_t v = vertices[i];
        float p[3];
        skinned(c, a, model, v, p);
        const float x = dot(p, s.ahead), z = dot(p, s.side);
        if (x <= s.near || x >= s.far || p[1] >= s.top || p[1] <= s.bottom) continue;
        if (std::none_of(s.spans.begin(), s.spans.end(), [&](const auto& r) { return z > r.first && z < r.second; })) continue;
        e.near = std::max(e.near, x - s.near), e.top = std::max(e.top, s.top - p[1]), e.far = std::max(e.far, s.far - x);
    }
    return e;
}

// The way out (world): the shortest exit, shared with the others when they are about as short, so that a limb
// going round the edge does not jump from one to the other. 'crossed': how far the hips are past the middle of
// the wall (m): before it nothing leaves by the far face, after it nothing by the near one.
bool way_out(const Exits& e, const Slab& s, float crossed, float out[3]) {
    out[0] = out[1] = out[2] = 0;
    if (e.near <= 0) return false;
    auto weight = [](float need) { return 1 / std::pow(std::max(need, 0.001f), 4.0f); };
    const float past = std::clamp(crossed / 0.3f + 0.5f, 0.0f, 1.0f);
    const float n = weight(e.near) * (1 - past), t = weight(e.top), f = weight(e.far) * past, all = n + t + f;
    const float along = (f * e.far - n * e.near) / all;
    for (int i = 0; i < 3; i++) out[i] = s.ahead[i] * along;
    out[1] += t * e.top / all;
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
    out.spans.clear(), out.bodies.clear();
    for (const Object& o : w.state.objects) {  // the pieces in line with it are the same wall
        float c[3], h[3];
        if (std::fabs(o.yaw - wall->yaw) > 0.01 || !one_box(w, o, c, h)) continue;
        if (std::fabs(dot(c, out.ahead) - middle) > 0.02f || std::fabs(h[thin] - half[thin]) > 0.02f || std::fabs(c[1] + h[1] - out.top) > 0.05f) continue;
        const float z = dot(c, out.side);
        out.spans.push_back({z - h[2 - thin], z + h[2 - thin]});
        out.bodies.push_back(o.body);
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
        const Exits e = exits(c, a, parts.vertices[p], model, s);
        out[p] = std::min({e.near, e.top, e.far});
    }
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
    for (int p : {TRUNK, LEFT_SHIN, RIGHT_SHIN}) {
        const Exits e = exits(c, a, parts.vertices[p], model, s, ENOUGH);
        body.near = std::max(body.near, e.near), body.top = std::max(body.top, e.top), body.far = std::max(body.far, e.far);
    }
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
