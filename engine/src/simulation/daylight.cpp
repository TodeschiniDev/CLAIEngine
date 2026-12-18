// The sky, the sun and the moon by the hour of the day. Read by the picture and by the match (how lit a place is).
#include "lamps.h"
#include "commands.h"
#include "detmath.h"
#include <algorithm>
#include <cmath>

namespace {

struct Moment {
    double hour, day, sky[3], ambient, sun, color[3];  // day: how well everything is seen with no lamp (0 to 1)
};
// Between two of them everything goes evenly. The sun gives way to the moon where neither shines (5.5 and 19.5).
constexpr Moment DAY[] = {
    {0, 0, {0.03, 0.045, 0.085}, 0.22, 0.26, {0.62, 0.75, 1}},
    {4.5, 0, {0.03, 0.045, 0.085}, 0.22, 0.26, {0.62, 0.75, 1}},
    {5.5, 0.3, {0.14, 0.15, 0.24}, 0.24, 0, {1, 0.6, 0.4}},
    {6.5, 0.8, {0.55, 0.42, 0.4}, 0.26, 0.25, {1, 0.65, 0.4}},
    {8, 1, {0.56, 0.66, 0.78}, 0.32, 0.58, {1, 0.9, 0.75}},
    {10, 1, {0.62, 0.71, 0.8}, 0.4, 0.7, {1, 0.97, 0.92}},
    {15.5, 1, {0.62, 0.71, 0.8}, 0.4, 0.7, {1, 0.97, 0.92}},
    {17.5, 1, {0.58, 0.58, 0.6}, 0.3, 0.5, {1, 0.75, 0.5}},
    {18.6, 0.8, {0.36, 0.37, 0.42}, 0.25, 0.22, {1, 0.55, 0.32}},
    {19.5, 0.3, {0.2, 0.21, 0.27}, 0.24, 0, {1, 0.5, 0.3}},
    {20.5, 0, {0.03, 0.045, 0.085}, 0.22, 0.26, {0.62, 0.75, 1}},
    {24, 0, {0.03, 0.045, 0.085}, 0.22, 0.26, {0.62, 0.75, 1}},
};

double tuned(const World& w, const std::string& name, double fallback) {
    auto it = name.empty() ? w.tuning.end() : w.tuning.find(name);
    return it == w.tuning.end() || it->second.text ? fallback : it->second.number;
}

}  // namespace

double hour_now(const World& w) {
    const Daylight& d = w.daylight;
    const double hour = tuned(w, d.hour_tunable, d.hour) + double(w.state.step) * STEP_SECONDS * tuned(w, d.speed_tunable, d.speed) / 3600;
    return hour - 24 * std::floor(hour / 24);
}

SkyNow sky_at(double hour) {
    size_t k = 1;
    while (k + 1 < std::size(DAY) && DAY[k].hour < hour) k++;
    const Moment &a = DAY[k - 1], &b = DAY[k];
    const double t = std::clamp((hour - a.hour) / (b.hour - a.hour), 0.0, 1.0);
    SkyNow s;
    s.hour = hour;
    for (int i = 0; i < 3; i++) s.sky[i] = a.sky[i] + (b.sky[i] - a.sky[i]) * t, s.sun_color[i] = a.color[i] + (b.color[i] - a.color[i]) * t;
    s.day = a.day + (b.day - a.day) * t;
    s.ambient = a.ambient + (b.ambient - a.ambient) * t, s.sun = a.sun + (b.sun - a.sun) * t;
    s.night = hour < 6 || hour >= 18.8;
    // The sun crosses the sky from east (+x) to west, leaning south; the moon stays high, so night shadows stay short.
    const bool sun = hour >= 5.5 && hour < 19.5;
    const double turn = sun ? std::clamp((hour - 5.5) / 14, 0.06, 0.94) * mat::PI : 1.9;
    const double way[3] = {mat::cos(turn), mat::sin(turn), 0.5}, n = std::sqrt(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]);
    for (int i = 0; i < 3; i++) s.way[i] = way[i] / n;
    return s;
}
