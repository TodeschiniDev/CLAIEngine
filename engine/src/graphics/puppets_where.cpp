// Where a puppet's limbs are, in numbers (conversation: "limbs", "inside").
#include "puppets_internal.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace puppets_detail;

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

bool Puppets::tip_at(const std::string& object, float out[3]) const {
    auto it = d->bodies.find(object);
    if (it == d->bodies.end() || !it->second.tipped) return false;
    std::copy(it->second.tip, it->second.tip + 3, out);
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
    if (b.hand >= 0 && b.support >= 0) {  // held with both hands: where the item points
        const Mat4 m = b.model * from_columns(b.anim->joint(b.hand)) * b.in_hand;
        std::snprintf(line, sizeof line, " item aponta %.1f graus, sobe %.1f, mira %.2f;", std::atan2(m.m[8], m.m[10]) * 57.2958f,
                      std::atan2(m.m[9], std::hypot(m.m[8], m.m[10])) * 57.2958f, b.aim);
        r += line;
    }
    if (b.tipped) std::snprintf(line, sizeof line, " ponta %.2f %.2f %.2f;", b.tip[0], b.tip[1], b.tip[2]), r += line;
    return r;
}

std::string Puppets::inside(const World& w, const std::string& object, const std::string& piece) {
    auto it = d->bodies.find(object);
    auto o = std::find_if(w.state.objects.begin(), w.state.objects.end(), [&](const Object& x) { return x.name == object; });
    if (it == d->bodies.end() || !it->second.anim || o == w.state.objects.end()) return "erro: nao e um personagem animado";
    Kind& k = d->kinds[o->archetype];
    Slab s;
    if (!k.asset || !piece_of(w, piece, it->second.yaw, s)) return "erro: " + piece + " nao e uma peca com caixas de colisao";
    if (!k.parts.ready) find_parts(*k.asset, *it->second.anim, k.parts);
    float deep[PARTS];
    depths(*k.asset, *it->second.anim, k.parts, it->second.model, s, deep);
    std::string r = "cm dentro:";
    char b[64];
    for (int p = 0; p < PARTS; p++) std::snprintf(b, sizeof b, " %s %.1f;", PART_NAMES[p], deep[p] * 100), r += b;
    return r;
}
