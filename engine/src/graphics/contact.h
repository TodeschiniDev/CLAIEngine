// Limbs against a piece being crossed: how far each part of the body is inside it, and the small correction
// that takes hands, feet and head out (docs/decisoes/contato.md). Picture only. It depends on nothing but the
// pose of the moment, so going back in time shows the same.
#pragma once
#include "animator.h"
#include "matrix.h"
#include <string>
#include <utility>
#include <vector>

struct World;
struct CharacterAsset;

// A piece seen by who crosses it: 'ahead' (unit, horizontal, its thin side) from the near to the far face.
struct Block { float near, far, left, right, bottom, top; };  // one box of it: along ahead, along side, heights
struct Slab {
    float ahead[3] = {0, 0, 1}, side[3] = {1, 0, 0};
    float near = 0, far = 0, top = 0, bottom = 0;  // along ahead; heights
    std::vector<std::pair<float, float>> spans;    // along side: this piece and the ones in line with it
    std::vector<uint32_t> bodies;                  // theirs
    std::vector<Block> blocks;  // what is solid (with the neighbours in line); on the ground: bottom far below (no way out)
};
// False when 'piece' is not a plain wall (one box, standing straight). yaw: where the character faces.
bool slab_of(const World& w, const std::string& piece, float yaw, Slab& out);
// Any piece with boxes (a plain wall too): a barrier, a wall with a window. Glass and shards (thinner than 6 cm) do
// not count. False: no such piece or no boxes.
bool piece_of(const World& w, const std::string& piece, float yaw, Slab& out);
// Whether the wall 'b' meets the wall 'a' at a corner (one of its ends on it), as tall.
bool corner(const Slab& a, const Slab& b);

// Skin vertices of each part, by the bone that moves them most.
enum Part { HEAD, LEFT_HAND, RIGHT_HAND, LEFT_FOOT, RIGHT_FOOT, LEFT_FOREARM, RIGHT_FOREARM, LEFT_SHIN, RIGHT_SHIN, TRUNK, PARTS };
extern const char* const PART_NAMES[PARTS];  // for the owner's and Claude's eyes (Portuguese)
struct BodyParts {
    std::vector<uint32_t> vertices[PARTS];
    bool ready = false;
};
void find_parts(const CharacterAsset& c, const Animator& a, BodyParts& out);

// How deep each part is inside the slab (m; 0 = outside), as posed now and drawn with 'model'.
void depths(const CharacterAsset& c, const Animator& a, const BodyParts& parts, const Mat4& model, const Slab& s, float out[PARTS]);

// How far the part is from the piece (m; 0 = touching or inside).
float distance(const CharacterAsset& c, const Animator& a, const BodyParts& parts, Part part, const Mat4& model, const Slab& s);

constexpr float MOST_PUSH = 0.15f;  // m: a bigger correction looks broken; better to move the body or change the clip
// Takes the body out of the slab: first all of it ('model' moves by what trunk and legs need), then hands, feet
// (bending arms and legs) and head (leaning the back). Each step up to MOST_PUSH.
void keep_out(const CharacterAsset& c, Animator& a, const BodyParts& parts, Mat4& model, const Slab& s);
