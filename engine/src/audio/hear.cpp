// Sounds with a place: which ear, how loud, how dull, how late.
#include "audio.h"
#include "hearing.h"
#include <algorithm>
#include <cmath>

Heard heard(const Vector3& at, const float ear[3], float yaw, double reach) {
    const float d[3] = {float(at.x) - ear[0], float(at.y) - ear[1], float(at.z) - ear[2]};
    const float far = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    const float side = far > 0.3f ? (d[0] * std::cos(yaw) - d[2] * std::sin(yaw)) / far : 0;  // 1 = straight to the right
    const float k = far / float(reach), loud = 1 / (1 + k * k);
    Heard h;
    h.left = loud * std::sqrt(0.5f * (1 - 0.8f * side)) * 1.414f, h.right = loud * std::sqrt(0.5f * (1 + 0.8f * side)) * 1.414f;
    h.dull = std::clamp(far / 120, 0.0f, 0.85f);
    h.delay = std::min(far / 343, 0.5f);
    return h;
}

void play_sounds(Audio& audio, World& w, const float ear[3], float yaw, bool quiet) {
    for (const PendingSound& s : w.pending_sounds) {
        if (quiet) break;
        double reach = 12;
        for (const SoundRecipe& r : w.sound_recipes)
            if (r.name == s.name) reach = r.reach;
        Heard h = s.placed ? heard(s.at, ear, yaw, reach) : Heard{};
        if (s.placed)
            if (const int n = walls_between(w, {ear[0], ear[1], ear[2]}, s.at); n > 0) {
                const float k = std::pow(0.35f, float(n));  // each wall: a third as loud, only the low notes
                h.left *= k, h.right *= k, h.dull = std::max(h.dull, n == 1 ? 0.8f : 0.92f);
            }
        if (h.left + h.right > 0.01f) audio.play(s.name, h.left, h.right, h.dull, h.delay);
    }
    w.pending_sounds.clear();
}
