#include "camera_rig.h"
#include <algorithm>

// A shot: the view jumps up (value "kick", degrees) and aside ("kick_side") in a few frames, and comes back by itself
// what the player did not already pull down. The jump goes into the next aim command, so a replay repeats it.
void CameraRig::kick(const Object& o, float dt, float pulled) {
    auto value = [&](const char* name) {
        auto it = o.values.find(name);
        return it == o.values.end() || it->second.text ? 0.0 : it->second.number;
    };
    const double now = value("shots");
    if (shots >= 0 && now == shots + 1) push += float(value("kick")) * 0.0174533f, push_side += float(value("kick_side")) * 0.0174533f, rested = 0;
    shots = now, rested += dt;
    const float part = std::min(1.0f, dt * 30), up = push * part;
    push -= up, risen += up, tilt -= up;  // less tilt: looks higher
    if (pulled > 0) risen = std::max(0.0f, risen - pulled);
    if (rested < 0.12f) return;
    const float back = risen * std::min(1.0f, dt * 6);
    risen -= back, tilt += back;
}
