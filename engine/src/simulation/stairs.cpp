#include "stairs.h"
#include <algorithm>
#include <cmath>

int stair_steps(double half_y) { return std::max(1, int(std::floor(2 * half_y / 0.19 + 0.5))); }

void stair_step(const StairSide& s, int i, double middle[3], double half[3]) {
    const int n = stair_steps(s.half_y);
    const double rise = 2 * s.half_y / n, run = 2 * s.half_z / n, top = -s.half_y + rise * (i + 1);
    const double base = s.under > 0 ? std::max(-s.half_y, top - s.under) : -s.half_y;
    middle[0] = 0, middle[1] = (top + base) / 2, middle[2] = -s.half_z + run * (i + 0.5);
    half[0] = s.half_x, half[1] = (top - base) / 2, half[2] = run / 2;
}

void stair_ramp(const StairSide& s, std::vector<float>& points, std::vector<uint32_t>& triangles) {
    // Seen from the side (z, y), around it. 10 cm before the steps: a round body on a slope is a little over the
    // line under its middle, and the feet end up on the steps (never more than half a step over or under).
    const double ahead = std::min(0.1, s.half_z), slope = s.half_y / s.half_z, hy = s.half_y, hz = s.half_z;
    const bool solid = s.under <= 0 || s.under >= 2 * hy;
    const double foot = solid ? hz : hz - (2 * hy - s.under) / slope;  // where the underside meets the floor
    std::vector<std::pair<double, double>> side = {{-hz - ahead, -hy}, {hz - ahead, hy}, {hz, hy}, {hz, solid ? -hy : hy - s.under}};
    if (!solid) side.push_back({std::max(foot, -hz - ahead + 0.01), -hy});
    const uint32_t n = uint32_t(side.size());
    points.clear(), triangles.clear();
    for (int x = -1; x <= 1; x += 2)
        for (const auto& [z, y] : side) points.insert(points.end(), {float(x * s.half_x), float(y), float(z)});
    for (uint32_t i = 0; i < n; i++) {  // the faces around; the order is the outside
        const uint32_t k = (i + 1) % n;
        triangles.insert(triangles.end(), {i, k, n + i, k, n + k, n + i});
    }
    // The two sides, cut in triangles: all from the corner at the top (the open kind is hollow under it).
    const uint32_t from = 1;
    for (uint32_t i = 2; i < n; i++) {
        const uint32_t a = i, b = (i + 1) % n;
        if (a == from || b == from) continue;
        triangles.insert(triangles.end(), {from, b, a, n + from, n + a, n + b});
    }
}
