// Heights along the roads: smoothed ground with a climb limit; junctions that the roads between them can reach.
#include "road_heights.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>

void road_profile(const std::vector<double>& natural, std::vector<uint8_t> pinned, std::vector<double>& y, bool closed, double climb) {
    const size_t count = natural.size();
    y.resize(count);
    for (size_t k = 0; k < count; k++) {  // smoothed over 8 m each way
        if (pinned[k]) continue;
        double sum = 0;
        int m = 0;
        for (long j = long(k) - 8; j <= long(k) + 8; j++)
            if (j >= 0 && j < long(count)) sum += natural[size_t(j)], m++;
        y[k] = sum / m;
    }
    for (size_t k = 1; k < count; k++)
        if (!pinned[k]) y[k] = std::clamp(y[k], y[k - 1] - climb, y[k - 1] + climb);
    if (closed && count > 1) y[count - 1] = y[0], pinned[count - 1] = 1;
    for (size_t k = count - 1; k-- > 0;)
        if (!pinned[k]) y[k] = std::clamp(y[k], y[k + 1] - climb, y[k + 1] + climb);
}

void junction_heights(const TerrainConfig& base, const std::vector<RoadShape>& shapes, std::vector<RoadJunction>& junctions) {
    std::vector<std::vector<double>> own(shapes.size());  // each road on the natural ground, no junctions
    for (size_t r = 0; r < shapes.size(); r++) {
        const RoadShape& s = shapes[r];
        std::vector<double> natural(s.x.size());
        for (size_t k = 0; k < s.x.size(); k++) natural[k] = terrain_height(base, s.x[k], s.z[k]);
        road_profile(natural, std::vector<uint8_t>(s.x.size(), 0), own[r], s.closed, s.climb);
    }
    for (RoadJunction& j : junctions) {
        double sum = 0;
        for (auto [r, k] : j.on) sum += own[r][k];
        j.y = sum / double(j.on.size());
    }
    std::vector<std::vector<std::pair<size_t, size_t>>> along(shapes.size());  // per road: (sample, junction)
    for (size_t i = 0; i < junctions.size(); i++)
        for (auto [r, k] : junctions[i].on) along[r].push_back({k, i});
    for (auto& list : along) std::sort(list.begin(), list.end());
    for (int round = 0; round < 50; round++) {
        bool moved = false;
        for (size_t r = 0; r < along.size(); r++) {
            const auto& list = along[r];
            for (size_t i = 0; i + 1 < list.size(); i++) {
                RoadJunction &a = junctions[list[i].second], &b = junctions[list[i + 1].second];
                if (&a == &b) continue;
                const double free = std::max(0.0, double(list[i + 1].first - list[i].first) - a.radius - b.radius - a.walk - b.walk - 2 * ROAD_SHOULDER);
                const double gap = b.y - a.y, room = shapes[r].climb * free * 0.95;
                if (std::fabs(gap) <= room) continue;
                const double half = (std::fabs(gap) - room) / 2 * (gap > 0 ? 1 : -1);
                a.y += half, b.y -= half, moved = true;
            }
        }
        if (!moved) break;
    }
}
