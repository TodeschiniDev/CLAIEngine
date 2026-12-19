#pragma once
#include <string>
#include <vector>
#include "physics.h"

struct World;
struct Object;

// lamp{} of the level: every piece of an archetype (a street lamp), or every character with a behavior (a torch),
// gives light. Both the picture and the match read it: what is lit on screen is what soldiers see well.
struct LampRule {
    std::string archetype, behavior;  // one of them
    Vector3 at;                       // from the base of its model, turned with it
    float color[3] = {1, 0.82f, 0.55f};
    double range = 10, intensity = 1;
    double angle = 60;  // degrees each side of where it points
    double tilt = 90;   // degrees below straight ahead (90 = down)
    double skip = 0.3;  // m: nothing nearer makes a shadow (its own shade, the hands that hold it)
    double bulb = 0.07; // radius of the glowing ball drawn there (0 = none)
    bool night = true;  // only from dusk to dawn
    std::string turn = "facing";  // a character's: the value (radians) that says where it points
    std::string off, on;  // values of the object: off ~= 0 = out (broken); on (when given) must be ~= 0
};
struct LitLamp {
    const LampRule* rule = nullptr;
    const Object* holder = nullptr;
    Vector3 at, way;  // way: where it points, length 1
};
std::vector<LitLamp> lamps_on(const World& w);
// The beacon{} on a piece (its archetype), where it points this step. False: there is none. It is one of lamps_on.
bool beacon_lamp(const World& w, LitLamp& out);
// Where the lamp of this object is (broken or not). False: it has none.
bool lamp_of(const World& w, const Object& o, LitLamp& out);

// daylight{} of the level: the hour (0 to 24) sets the sky, the sun or the moon.
struct Daylight {
    bool exists = false;
    double hour = 12, speed = 0;             // speed: minutes of the day per real minute
    std::string hour_tunable, speed_tunable;  // names of tunables instead
    std::string bright;                      // a test switch: the picture at noon, to build the level
};
struct SkyNow {
    double hour = 12;
    double sky[3], sun_color[3], way[3];  // way: toward the sun or the moon, length 1
    double ambient = 0, sun = 0, day = 1;  // day: how well everything is seen with no lamp (0 to 1)
    bool night = false;  // lamps are on
};
double hour_now(const World& w);
SkyNow sky_at(double hour);
// How well something at p is lit: 0 (a shadow at night) to 1 (by day, or under a lamp). 'self' = not in the way.
double light_at(const World& w, const Vector3& p, const Object* self);
