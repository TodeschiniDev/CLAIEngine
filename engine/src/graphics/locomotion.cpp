#include "locomotion.h"
#include <algorithm>
#include <cmath>

namespace {

const float STILL = 0.4f;                          // m/s: slower than this counts as standing
const float JUMP_TIME = 0.05f, FALL_TIME = 0.25f;  // a jump (going up) counts at once; a fall only after a while
const float AIR_GAP = 0.3f;  // m: feet higher than this over the ground. Running up a step or a curb pops the body up
                             // a little and off the ground for a moment: not a jump.
const float GRAVITY = 9.81f;
const float TOO_SLOW = 0.8f;  // of the clip's own speed

}  // namespace

ClipChoice Locomotion::choose(const Archetype& a, const ClipTable& clips, const Motion& m) {
    // The armed version of a state when it has one and holds its weapon; otherwise the plain one ("" = none).
    auto plain = [&](const std::string& state) -> std::string {
        if (m.armed && clips.count("armed_" + state)) return "armed_" + state;
        return clips.count(state) ? state : "";
    };
    auto pick = [&](const std::string& state) -> std::string {  // in the stance when it has that clip
        const std::string s = m.stance.empty() ? "" : plain(m.stance + "_" + state);
        return s.empty() ? plain(state) : s;
    };
    auto info = [&](const std::string& clip) { return clips.at(clip); };
    auto done = [&](const std::string& clip, float rate, bool loop) {
        last = clip;
        return ClipChoice{clip, rate, loop, clips.at(clip).from};
    };

    if (const std::string pose = m.pose.empty() ? "" : plain(m.pose); !pose.empty()) return done(pose, m.pose_rate, false);
    const bool in_air = m.gap > AIR_GAP && (m.air > FALL_TIME || (m.air > JUMP_TIME && m.up > 1));
    if (in_air) {
        const std::string rise = pick("jump_up"), fall = pick("jump_loop"), whole = pick("jump");
        if (!rise.empty() || !fall.empty()) {  // jump in parts: going up, in the air, landing
            was_in_air = true;
            if (!rise.empty() && (m.up > 0.5f || fall.empty())) {
                if (last != rise) jump_rate = std::clamp(info(rise).length / std::max(m.up / GRAVITY, 0.2f), 0.5f, 1.5f);
                return done(rise, jump_rate, false);
            }
            return done(fall, 1, true);
        }
        if (!whole.empty()) {  // one clip for the whole jump: stretched to last until the landing (flat ground)
            was_in_air = true;
            if (last != whole) {
                const float left = m.up > 0 ? 2 * m.up / GRAVITY : 0.4f;
                jump_rate = std::clamp(info(whole).length / left, 0.3f, 1.5f);
            }
            return done(whole, jump_rate, false);
        }
    }
    if (m.air == 0 && was_in_air) {  // just landed
        was_in_air = false;
        const std::string land = pick("jump_land");
        landing = land.empty() ? 0 : info(land).length;
    }
    if (landing > 0) {
        landing -= m.dt;
        const std::string land = pick("jump_land");
        if (!land.empty() && m.speed < STILL * 2) return done(land, 1, false);
        landing = 0;  // moving on: straight to walking or running
    }

    static const char* ways[] = {"", "_forward_right", "_right", "_backward_right", "_backward", "_backward_left", "_left", "_forward_left"};
    const std::string way = m.strafing ? ways[(int(std::lround(m.way / 0.7853982f)) + 8) % 8] : "";
    const std::string idle = pick("idle");
    if (m.speed < STILL) return done(idle, 1, true);
    // Keeping its facing (aiming, back to a wall): only clips made for that side, when there are any.
    const bool sideways = !way.empty() && (!pick("walk" + way).empty() || !pick("run" + way).empty());
    // "jog" fills the gap between the plain walk and run, empty hands and standing: with a weapon its arms would
    // swing the weapon through the body, crouched it would stand up.
    const bool own_steps = (m.armed && clips.count("armed_walk")) || (!m.stance.empty() && !plain(m.stance + "_walk").empty());
    // The gait whose own speed is closest to the body's: its feet slide the least.
    std::string best;
    float best_speed = 1, best_gap = 1e9f;
    const struct {
        const char* state;
        double fallback;
    } gaits[] = {{"walk", a.walk_speed}, {"jog", (a.walk_speed + a.run_speed) / 2}, {"run", a.run_speed}, {"sprint", a.run_speed * 1.5}};
    for (const auto& g : gaits) {
        std::string clip = pick(g.state + way);
        if (clip.empty() && sideways) continue;
        if (clip.empty()) clip = pick(g.state);
        if (clip == "jog" && own_steps) continue;
        if (clip.empty()) continue;
        const float s = info(clip).speed > 0.1f ? info(clip).speed : float(g.fallback);
        float gap = std::fabs(std::log(m.speed / s));
        if (m.speed < s * TOO_SLOW) gap *= 2;  // a run played slowly looks like slow motion: rather a quick walk
        if (gap < best_gap) best = clip, best_speed = s, best_gap = gap;
    }
    if (best.empty()) return done(idle, 1, true);
    return done(best, std::clamp(m.speed / best_speed, 0.6f, 1.6f), true);
}
