// Which clip an animated character plays, from what its body does: still, walk, run, sprint, in the air,
// landing, with or without its weapon ("armed_" clips), in a stance ("crouch_" clips) or a pose the game sets. Pure logic, no files: tested without assets.
#pragma once
#include "presentation.h"
#include <map>
#include <string>

struct ClipInfo {
    float length = 0;  // seconds
    float speed = 0;   // m/s at which its feet do not slide (0 = unknown: the archetype's walk/run speed)
    bool loop = true;
    float from = 0;  // starts that far in (seconds)
};
using ClipTable = std::map<std::string, ClipInfo>;  // clips the character has, by state name

struct Motion {
    float speed = 0;  // sideways, m/s
    float up = 0;     // vertical speed, m/s
    float air = 0;    // seconds off the ground (0 = on the ground)
    float gap = 0;    // meters from the feet to the ground below (a step or a curb leaves it small)
    float dt = 0;
    bool armed = false;
    std::string stance;  // value "stance" (text): "<stance>_<state>" clips first (crouch_walk...)
    std::string pose;    // value "pose" (text): plays that clip once and holds its end (knocked down...)
    float pose_rate = 1;  // value "pose_rate": how fast the pose clip plays (1 = as made)
    bool strafing = false;  // faces where it aims whatever way it walks: walk_left, walk_backward_right...
    float way = 0;          // then: which way it walks, radians from where it faces (right > 0)
};

struct ClipChoice {
    std::string clip;
    float rate = 1;
    bool loop = true;
    float from = 0;
};

class Locomotion {
public:
    ClipChoice choose(const Archetype& a, const ClipTable& clips, const Motion& m);

private:
    std::string last;
    float jump_rate = 1, landing = 0;
    bool was_in_air = false;
};
