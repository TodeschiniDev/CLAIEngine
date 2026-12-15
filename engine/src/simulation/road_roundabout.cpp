#include "road_roundabout.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

constexpr int STEPS = 64;  // samples per curve when looking for where it crosses the ring

std::string name_of(int n) {
    char b[32];
    std::snprintf(b, sizeof b, "road_%03d", n);
    return b;
}

double length(const std::vector<RoadPoint>& p) {
    double sum = 0;
    for (size_t i = 1; i < p.size(); i++) sum += std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z);
    return sum;
}

// The parts of a road outside the circle, each ending (or starting) exactly on it. 'touched' = it went inside.
std::vector<std::vector<RoadPoint>> outside_parts(const Road& r, double cx, double cz, double radius, bool& touched) {
    auto inside = [&](double x, double z) { return std::hypot(x - cx, z - cz) < radius; };
    const size_t n = r.points.size(), count = road_pieces(r);
    const bool loop = r.closed && n >= 3;
    size_t s = 0;  // a loop starts at a point outside (all inside: nothing is left)
    while (loop && s < n && inside(r.points[s].x, r.points[s].z)) s++;
    touched = false;
    if (s == n) return touched = true, std::vector<std::vector<RoadPoint>>{};
    std::vector<std::vector<RoadPoint>> parts;
    std::vector<RoadPoint> now;
    bool in = inside(r.points[s].x, r.points[s].z);
    if (!in) now.push_back(r.points[s]);
    for (size_t k = 0; k < count; k++) {
        const size_t i = loop ? (s + k) % n : k;
        for (int step = 1; step <= STEPS; step++) {
            double x, z;
            road_piece_point(r, i, double(step) / STEPS, x, z);
            if (inside(x, z) == in) continue;
            double lo = double(step - 1) / STEPS, hi = double(step) / STEPS;  // where exactly: halve 30 times
            for (int h = 0; h < 30; h++) {
                const double mid = (lo + hi) / 2;
                road_piece_point(r, i, mid, x, z);
                (inside(x, z) == in ? lo : hi) = mid;
            }
            road_piece_point(r, i, hi, x, z);
            const double a = std::atan2(z - cz, x - cx);  // exactly on the ring's middle line
            const RoadPoint cut{cx + std::cos(a) * radius, cz + std::sin(a) * radius};
            touched = true;
            if (!in) now.push_back(cut), parts.push_back(now), now.clear();
            else now = {cut};
            in = !in;
        }
        if (!in) now.push_back(r.points[(i + 1) % n]);
    }
    if (!in && now.size() >= 2) {
        if (loop && !parts.empty()) now.insert(now.end(), parts[0].begin() + 1, parts[0].end()), parts[0] = now;  // back where it began
        else parts.push_back(now);
    }
    std::vector<std::vector<RoadPoint>> kept;
    for (auto& p : parts)
        if (p.size() >= 2 && length(p) >= 1) kept.push_back(p);
    return kept;
}

}  // namespace

double roundabout_radius(const Road& ring, double& x, double& z) {
    if (!ring.closed || ring.points.size() < 3) return 0;
    x = z = 0;
    for (const RoadPoint& p : ring.points) x += p.x / double(ring.points.size()), z += p.z / double(ring.points.size());
    double low = 1e30, high = 0;
    for (const RoadPoint& p : ring.points) low = std::min(low, std::hypot(p.x - x, p.z - z)), high = std::max(high, std::hypot(p.x - x, p.z - z));
    return high - low < 0.02 * high ? (low + high) / 2 : 0;
}

bool resize_roundabout(std::vector<Road>& roads, const std::string& ring, double radius) {
    double x = 0, z = 0, old = 0;
    for (const Road& r : roads)
        if (r.name == ring) old = roundabout_radius(r, x, z);
    if (old <= 0 || radius <= 0) return false;
    auto move = [&](RoadPoint& p) {
        const double d = std::hypot(p.x - x, p.z - z);
        if (d > 1e-9) p.x = x + (p.x - x) * radius / d, p.z = z + (p.z - z) * radius / d;
    };
    for (Road& r : roads) {
        if (r.name == ring) {
            for (RoadPoint& p : r.points) move(p);
        } else if (!r.closed && !r.points.empty()) {
            for (RoadPoint* p : {&r.points.front(), &r.points.back()})
                if (std::fabs(std::hypot(p->x - x, p->z - z) - old) < 0.6) move(*p);
        }
    }
    return true;
}

bool make_roundabout(std::vector<Road>& roads, double x, double z, double radius, int& next, std::string& ring) {
    std::vector<Road> out;
    const Road* widest = nullptr;
    for (const Road& r : roads) {
        bool touched = false;
        const auto parts = r.points.size() < 2 ? std::vector<std::vector<RoadPoint>>{} : outside_parts(r, x, z, radius, touched);
        if (!touched) {
            out.push_back(r);
            continue;
        }
        if (!widest || r.width > widest->width) widest = &r;
        for (size_t i = 0; i < parts.size(); i++) {
            Road piece = r;
            piece.closed = false, piece.points = parts[i];
            if (i) piece.name = name_of(next++);
            out.push_back(piece);
        }
    }
    if (!widest) return false;
    Road loop;
    loop.name = ring = name_of(next++), loop.kind = widest->kind, loop.width = widest->width, loop.sidewalk = widest->sidewalk, loop.bank = widest->bank, loop.closed = true;
    for (int k = 0; k < 8; k++) {  // 8 points: the automatic handles make it within 1% of a circle
        const double a = (k + 0.5) * 0.785398163;
        loop.points.push_back({x + std::cos(a) * radius, z + std::sin(a) * radius});
    }
    out.push_back(loop);
    roads = out;
    return true;
}
