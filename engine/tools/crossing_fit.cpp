// crossing_fit: where the piece's middle falls in a crossing's animation (m ahead of where the hips start), found by
// the character's own skin: least of the body inside the piece, and hands and feet that press on something touching
// it. Nobody guesses the number; tools/clip_paths.py writes it into the game. No window, no card.
//   crossing_fit <character.fbx> <clip.fbx> <from s> <piece.col> <where along the piece, m> <release s> <path>
//                [--wall <height the clip was made for> <t0> <t1> <t2> <t3>] [--at <middle>]
// path: "time, meters, ..." (asset_info --caminho). --at: also how it looks there, as the clip is and corrected.
#include "animator.h"
#include "collision_mesh.h"
#include "commands.h"
#include "contact.h"
#include "world.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

namespace {

constexpr float TALL = 1.8f;  // m: the player's capsule
constexpr float STEP = 1 / 30.0f;

struct Crossing {
    CharacterAsset person;
    explicit Crossing(const char* model) : person(load_character(model)) {}
    BodyParts parts;
    Slab piece;  // its middle at 0
    float from = 0, release = 0;
    std::vector<float> path;
    float fit[5] = {0, 0, 0, 0, 0};  // --wall
};

float ahead(const std::vector<float>& path, float t) {
    for (size_t i = 2; i + 1 < path.size(); i += 2)
        if (t <= path[i]) return path[i - 1] + (path[i + 1] - path[i - 1]) * (t - path[i - 2]) / (path[i] - path[i - 2]);
    return path.back();
}

float ease(float a) { return a = std::clamp(a, 0.0f, 1.0f), a * a * (3 - 2 * a); }

// As the game moves the body (ProjetoFOB: crossing_step, fit_weight).
Mat4 placed(const Crossing& c, float t, float middle) {
    float dip = 0;
    if (c.fit[0] > 0) {
        const float w = t < c.fit[2] ? ease((t - c.fit[1]) / (c.fit[2] - c.fit[1])) : t < c.fit[3] ? 1 : 1 - ease((t - c.fit[3]) / (c.fit[4] - c.fit[3]));
        dip = std::clamp(c.piece.top - c.fit[0], -1.0f, 0.3f) * w;
    }
    const float at[3] = {0, dip, ahead(c.path, t) - middle}, none[4] = {0, 0, 0, 1};
    return Mat4::object(at, none, TALL / c.person.height);
}

void joint_at(const Animator& a, int j, const Mat4& m, float out[3]) {
    const auto p = a.joint(j);
    for (int i = 0; i < 3; i++) out[i] = m.m[i] * p[12] + m.m[4 + i] * p[13] + m.m[8 + i] * p[14] + m.m[12 + i];
}

// Pressing on something: still (m/s) for that many frames (a limb slowing down in the air is not). Feet running up a
// wall (--wall) barely stop.
struct Press { float speed; int frames; };
constexpr Press LIMB{0.35f, 5}, RUNNING{1.0f, 2};
constexpr double EASY = 0.15;  // hands, feet and head inside weigh less: the correction takes them out, but it never fills a gap
constexpr const char* ENDS[4] = {"LeftHand", "RightHand", "LeftFoot", "RightFoot"};

// Least is best. Where a hand or foot stays still in the world over the ground it must be pressing on the piece.
double score(const Crossing& c, float middle) {
    Animator a(c.person);
    a.play("clip", false, 0.01f, c.from);
    double bad = 0;
    float before[4][3];
    int joint[4], still[4] = {0, 0, 0, 0};
    for (int e = 0; e < 4; e++) joint[e] = a.find_joint(ENDS[e]);
    for (float t = 0; t <= c.release; t += STEP) {
        a.hold(c.from + t, 1), a.update(0);
        const Mat4 m = placed(c, t, middle);
        float deep[PARTS];
        depths(c.person, a, c.parts, m, c.piece, deep);
        for (int p = 0; p < PARTS; p++) bad += deep[p] * deep[p] * (p <= RIGHT_FOOT ? EASY : 1);
        for (int e = 0; e < 4; e++) {
            float p[3];
            joint_at(a, joint[e], m, p);
            const float moved = t > 0 ? std::hypot(p[0] - before[e][0], p[1] - before[e][1], p[2] - before[e][2]) / STEP : 9;
            std::copy(p, p + 3, before[e]);
            const Press& press = e >= 2 && c.fit[0] > 0 ? RUNNING : LIMB;
            still[e] = moved > press.speed || p[1] < (e < 2 ? 0.3f : 0.4f) ? 0 : still[e] + 1;
            if (still[e] < press.frames) continue;
            const float gap = std::min(0.15f, distance(c.person, a, c.parts, Part(LEFT_HAND + e), m, c.piece));
            bad += gap * gap;
        }
    }
    return bad;
}

void report(const Crossing& c, float middle) {
    float raw[PARTS] = {}, fixed[PARTS] = {}, jump = 0;
    float last[4][3] = {};
    Animator a(c.person);
    a.play("clip", false, 0.01f, c.from);
    for (float t = 0.15f; t <= c.release; t += 1 / 60.0f) {
        a.hold(c.from + t, 1), a.update(0);
        Mat4 m = placed(c, t, middle);
        float deep[PARTS], was[4][3];
        depths(c.person, a, c.parts, m, c.piece, deep);
        for (int p = 0; p < PARTS; p++) raw[p] = std::max(raw[p], deep[p]);
        for (int e = 0; e < 4; e++) joint_at(a, a.find_joint(ENDS[e]), m, was[e]);
        keep_out(c.person, a, c.parts, m, c.piece);
        depths(c.person, a, c.parts, m, c.piece, deep);
        for (int p = 0; p < PARTS; p++) fixed[p] = std::max(fixed[p], deep[p]);
        for (int e = 0; e < 4; e++) {  // how much the correction changes from one step to the next
            float now[3], change = 0;
            joint_at(a, a.find_joint(ENDS[e]), m, now);
            for (int i = 0; i < 3; i++) now[i] -= was[e][i], change = std::hypot(change, now[i] - last[e][i]), last[e][i] = now[i];
            if (t > 0.17f) jump = std::max(jump, change);
        }
    }
    std::printf("cm dentro, como a animacao -> corrigido:");
    for (int p = 0; p < PARTS; p++) std::printf(" %s %.0f->%.0f;", PART_NAMES[p], raw[p] * 100, fixed[p] * 100);
    std::printf(" maior salto da correcao num passo: %.0f cm\n", jump * 100);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 8) return std::printf("uso: ver o comeco de engine/tools/crossing_fit.cpp\n"), 1;
    try {
        Crossing c(argv[1]);
        load_clip(c.person, "clip", argv[2]);
        c.from = float(std::atof(argv[3])), c.release = float(std::atof(argv[6]));
        std::istringstream numbers(argv[7]);
        for (std::string n; std::getline(numbers, n, ',');) c.path.push_back(float(std::atof(n.c_str())));
        float at = -1;
        for (int i = 8; i < argc; i++) {
            if (!std::strcmp(argv[i], "--wall") && i + 5 < argc)
                for (float& f : c.fit) f = float(std::atof(argv[++i]));
            else if (!std::strcmp(argv[i], "--at") && i + 1 < argc) at = float(std::atof(argv[++i]));
        }
        std::ifstream file(argv[4]);
        std::stringstream text;
        text << file.rdbuf();
        auto shape = std::make_shared<CollisionMesh>();
        if (const std::string wrong = read_collision(text.str(), *shape); !wrong.empty() || shape->boxes.empty())
            return std::printf("erro: %s: %s\n", argv[4], wrong.empty() ? "sem caixas" : wrong.c_str()), 1;
        Game j;
        Archetype kind;
        kind.name = kind.visual = "piece";
        j.world.archetypes["piece"] = kind, j.world.collisions["piece"] = shape;
        Object o;
        o.name = o.archetype = "piece", o.shape = ShapeKind::mesh, o.movable = false, o.half_height = 1, o.origin = {-std::atof(argv[5]), 1, 0};
        add_object(j.world, o);
        if (!piece_of(j.world, "piece", 0, c.piece)) return std::printf("erro: peca sem caixas\n"), 1;
        const float center = (c.piece.near + c.piece.far) / 2;  // the game measures from the middle of its depth
        c.piece.near -= center, c.piece.far -= center;
        for (Block& b : c.piece.blocks) b.near -= center, b.far -= center;
        Animator first(c.person);
        find_parts(c.person, first, c.parts);
        // Coarse, then fine around the best; a flat stretch (nothing touches): its middle.
        double best = 1e9;
        std::vector<std::pair<float, double>> all;
        for (float m = 0; m <= c.path.back(); m += 0.05f) all.push_back({m, score(c, m)}), best = std::min(best, all.back().second);
        const float near = std::min_element(all.begin(), all.end(), [](auto x, auto y) { return x.second < y.second; })->first;
        for (float m = near - 0.15f; m <= near + 0.15f; m += 0.01f) all.push_back({m, score(c, m)}), best = std::min(best, all.back().second);
        float low = 1e9f, high = -1e9f;
        for (const auto& [m, s] : all)
            if (std::fabs(m - near) < 0.3f && s <= best * 1.02 + 1e-4) low = std::min(low, m), high = std::max(high, m);
        const float middle = (low + high) / 2;
        std::printf("%.2f\n", middle);
        if (at < 0) return 0;
        std::printf("nota: %.4f em %.2f; %.4f em %.2f\n", score(c, middle), middle, score(c, at), at);
        std::printf("%.2f: ", middle), report(c, middle);
        std::printf("%.2f: ", at), report(c, at);
    } catch (const std::exception& e) {
        return std::printf("erro: %s\n", e.what()), 1;
    }
    return 0;
}
