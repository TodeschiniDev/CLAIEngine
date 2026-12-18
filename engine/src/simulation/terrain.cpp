#include "terrain.h"
#include "road.h"
#include <algorithm>
#include <cmath>

namespace {

uint64_t mix(uint64_t x) {  // splitmix64 step: good spread, only integer math
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

double hash01(uint64_t seed, int64_t a, int64_t b) {
    uint64_t h = mix(seed ^ mix(uint64_t(a) * 0x632BE59BD9B4E019ull ^ mix(uint64_t(b))));
    return double(h >> 11) * (1.0 / 9007199254740992.0);
}

double fade(double t) { return t * t * (3 - 2 * t); }

// Value noise: random heights on an integer grid, smoothly blended in between.
double noise(uint64_t seed, double x, double z) {
    const double fx = std::floor(x), fz = std::floor(z);
    const int64_t ix = int64_t(fx), iz = int64_t(fz);
    const double tx = fade(x - fx), tz = fade(z - fz);
    const double a = hash01(seed, ix, iz), b = hash01(seed, ix + 1, iz);
    const double c = hash01(seed, ix, iz + 1), d = hash01(seed, ix + 1, iz + 1);
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * tz;
}

double smoothstep(double e0, double e1, double x) {
    double t = std::clamp((x - e0) / (e1 - e0), 0.0, 1.0);
    return t * t * (3 - 2 * t);
}

}  // namespace

namespace {
double rules_height(const TerrainConfig& c, double x, double z) {
    // Hills: 4 octaves of noise (big shapes first, then detail).
    double h = 0, amp = 1, freq = 1.0 / 220, total = 0;
    for (int o = 0; o < 4; o++) {
        h += noise(c.seed + uint64_t(o), x * freq, z * freq) * amp;
        total += amp, amp *= 0.5, freq *= 2;
    }
    h /= total;  // 0 to 1
    const double half = c.size / 2;
    if (c.hills_edge) {  // a square closed by hills, higher where the noise is
        const double d = std::max(std::fabs(x), std::fabs(z)) / half;
        return 2 + h * c.height + c.rim * smoothstep(0.82, 0.93, d) * (0.75 + 0.5 * h);
    }
    // Island: full height in the middle, sinks under the sea near the edge.
    const double d = std::sqrt(x * x + z * z) / half;
    const double land = 1 - smoothstep(0.45, 0.9, d);
    return 2 + h * c.height * land - 14 * smoothstep(0.75, 1.0, d);
}

double calm_height(const TerrainConfig& c, double x, double z) {
    const double h = rules_height(c, x, z);
    if (c.flat_radius <= 0) return h;
    const double level = std::isnan(c.flat_height) ? rules_height(c, 0, 0) : c.flat_height;
    return level + (h - level) * smoothstep(c.flat_radius, c.flat_radius + c.flat_blend, std::sqrt(x * x + z * z));
}
}  // namespace

double terrain_height(const TerrainConfig& c, double x, double z) {
    const double h = calm_height(c, x, z) + (c.layer ? layer_height(*c.layer, c.chunk / (c.samples - 1), x, z) : 0);
    return c.roads ? road_ground(*c.roads, x, z, h, c.layer ? firm_height(*c.layer, c.chunk / (c.samples - 1), x, z) : 0) : h;
}

std::vector<float> chunk_heights(const TerrainConfig& c, int cx, int cz) {
    std::vector<float> h(size_t(c.samples) * size_t(c.samples));
    const double step = c.chunk / (c.samples - 1), x0 = cx * c.chunk, z0 = cz * c.chunk;
    const int64_t g0 = int64_t(cx) * (c.samples - 1), h0 = int64_t(cz) * (c.samples - 1);  // first sample point
    for (int j = 0; j < c.samples; j++)
        for (int i = 0; i < c.samples; i++) {
            const double x = x0 + i * step, z = z0 + j * step;
            const double g = calm_height(c, x, z) + (c.layer ? layer_point(*c.layer, g0 + i, h0 + j) : 0);
            h[size_t(j) * size_t(c.samples) + size_t(i)] = float(c.roads ? road_ground(*c.roads, x, z, g, c.layer ? firm_point(*c.layer, g0 + i, h0 + j) : 0) : g);
        }
    return h;
}

std::vector<PropPlan> chunk_props(const TerrainConfig& c, int cx, int cz) {
    std::vector<PropPlan> r;
    const int trees = int(c.trees * 2 * hash01(c.seed ^ 0x7EE5, cx, cz) + 0.5);
    const int rocks = int(c.rocks * 2 * hash01(c.seed ^ 0x50C5, cx, cz) + 0.5);
    for (int k = 0; k < trees + rocks; k++) {
        const int kind = k < trees ? 0 : 1;
        const double x = (cx + hash01(c.seed ^ 0xA1, cx * 977 + k, cz)) * c.chunk;
        const double z = (cz + hash01(c.seed ^ 0xB2, cx, cz * 977 + k)) * c.chunk;
        const double y = terrain_height(c, x, z);
        if (y < 1.5) continue;  // nothing grows on the beach or under the sea
        if (c.flat_radius > 0 && !c.flat_props && x * x + z * z < c.flat_radius * c.flat_radius) continue;  // the city
        if (c.roads && on_road(*c.roads, x, z)) continue;
        if (c.layer && bare_at(*c.layer, c.chunk / (c.samples - 1), x, z)) continue;  // cleared by the owner
        const double size = kind == 0 ? 0.8 + 0.4 * hash01(c.seed ^ 0xC3, k, cx + cz) : 0.5 + 0.9 * hash01(c.seed ^ 0xD4, k, cx - cz);
        r.push_back({kind, x, y, z, size});
    }
    return r;
}

std::vector<std::pair<int, int>> wanted_chunks(const TerrainConfig& c, double x, double z) {
    std::vector<std::pair<int, int>> r;
    const int reach = int(std::ceil(c.load_radius / c.chunk)) + 1;
    const int fx = int(std::floor(x / c.chunk)), fz = int(std::floor(z / c.chunk));
    const int limit = int(std::ceil(c.size / 2 / c.chunk));
    for (int dz = -reach; dz <= reach; dz++)
        for (int dx = -reach; dx <= reach; dx++) {
            const int cx = fx + dx, cz = fz + dz;
            if (cx < -limit || cx >= limit || cz < -limit || cz >= limit) continue;
            const double mx = (cx + 0.5) * c.chunk - x, mz = (cz + 0.5) * c.chunk - z;
            if (mx * mx + mz * mz <= c.load_radius * c.load_radius) r.push_back({cx, cz});
        }
    // Nearest first (then by coordinates): the chunk under the focus loads before the far ones.
    std::stable_sort(r.begin(), r.end(), [&](auto a, auto b) {
        auto d2 = [&](std::pair<int, int> p) {
            const double mx = (p.first + 0.5) * c.chunk - x, mz = (p.second + 0.5) * c.chunk - z;
            return mx * mx + mz * mz;
        };
        return d2(a) < d2(b);
    });
    return r;
}
