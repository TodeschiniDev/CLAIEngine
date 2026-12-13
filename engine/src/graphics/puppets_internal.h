// Inside of Puppets, shared by puppets.cpp (drawing) and puppets_where.cpp (where the limbs are, for Claude).
#pragma once
#include "puppets.h"
#include "animator.h"
#include "character_asset.h"
#include "contact.h"
#include "locomotion.h"
#include <map>
#include <memory>
#include <string>

namespace puppets_detail {

struct Kind {
    std::unique_ptr<CharacterAsset> asset;
    BodyParts parts;  // filled when first needed (contact.h)
    int mesh = -1, texture = -1, held_mesh = -1;
};

struct Body {
    std::unique_ptr<Animator> anim;
    Locomotion locomotion;
    ClipTable clips;  // its clips, speeds already in m/s for its size
    int hand = -1, support = -1;
    float yaw = 0, air = 0, aim = 0;  // aim: 0 to 1, how far the gun is raised
    Mat4 in_hand;  // the item in the holding hand, as last held with both (a reload takes the other one off it)
    bool seen = false;
    Mat4 model;  // where it was drawn last (for limbs())
};

// Point p (item space) through matrix m.
inline void apply(const Mat4& m, const double p[3], float out[3]) {
    for (int i = 0; i < 3; i++)
        out[i] = m.m[i] * float(p[0]) + m.m[4 + i] * float(p[1]) + m.m[8 + i] * float(p[2]) + m.m[12 + i];
}

inline Mat4 from_columns(const std::array<float, 16>& a) {
    Mat4 m;
    std::copy(a.begin(), a.end(), m.m);
    return m;
}
// Turns the back so the line from 'hand' to 'support' (a gun held with both) points 'pitch' radians up, straight
// ahead of the body. weight: 0 to 1. puppets_aim.cpp.
void raise_gun(Animator& a, int hand, int support, float pitch, float weight);
// The inverse of a turn + place (+ the same scale on all sides).
Mat4 inverse(const Mat4& m);

}  // namespace puppets_detail

struct Puppets::Impl {
    std::string folder;
    std::map<std::string, puppets_detail::Kind> kinds;  // archetype -> loaded art (asset empty = not usable)
    std::map<std::string, puppets_detail::Body> bodies;  // object name -> its puppet
    double last_time = -1;

    puppets_detail::Kind& kind(Video& video, const Archetype& a, std::string& notes);  // loaded when first used
};
