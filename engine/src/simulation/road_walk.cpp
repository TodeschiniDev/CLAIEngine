#include "road_walk.h"
#include <algorithm>
#include <cmath>

namespace {

struct Edge {  // a point of the curb line: where, which way is outward (away from the asphalt), the road height
    double x, z, ox, oz, y;
};

// The band from each curb point outward 'width' meters, ROAD_CURB high: top, curb face, outer face. For the
// physics ('solid') the curb is a short ramp (a capsule rolls up it instead of hopping over a sharp edge).
constexpr double RAMP = 0.6;

void band(const std::vector<Edge>& line, double width, std::vector<float>& out, bool solid) {
    // The physics sees only a triangle's front (corners counterclockwise seen from it): tops face up, the
    // standing faces toward (hx, hz).
    auto tri = [&](double ax, double ay, double az, double bx, double by, double bz, double cx, double cy, double cz, double hx, double hz) {
        const double ux = bx - ax, uy = by - ay, uz = bz - az, vx = cx - ax, vy = cy - ay, vz = cz - az;
        const double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
        const double length = std::sqrt(nx * nx + ny * ny + nz * nz);
        if (length < 1e-12) return;
        const bool flip = std::fabs(ny) > 0.05 * length ? ny < 0 : nx * hx + nz * hz < 0;
        if (flip) std::swap(bx, cx), std::swap(by, cy), std::swap(bz, cz);
        out.insert(out.end(), {float(ax), float(ay), float(az), float(bx), float(by), float(bz), float(cx), float(cy), float(cz)});
    };
    for (size_t k = 0; k + 1 < line.size(); k++) {
        const Edge &a = line[k], &b = line[k + 1];
        const double ax = a.x + a.ox * width, az = a.z + a.oz * width, bx = b.x + b.ox * width, bz = b.z + b.oz * width;
        const double at = a.y + ROAD_CURB, bt = b.y + ROAD_CURB, in = solid ? RAMP : 0;
        const double ix = a.x + a.ox * in, iz = a.z + a.oz * in, jx = b.x + b.ox * in, jz = b.z + b.oz * in;  // where the top starts
        tri(ix, at, iz, ax, at, az, bx, bt, bz, 0, 0), tri(ix, at, iz, bx, bt, bz, jx, bt, jz, 0, 0);                  // top
        tri(a.x, a.y, a.z, ix, at, iz, jx, bt, jz, -a.ox, -a.oz), tri(a.x, a.y, a.z, jx, bt, jz, b.x, b.y, b.z, -a.ox, -a.oz);  // curb (or ramp)
        tri(ax, at, az, ax, a.y, az, bx, b.y, bz, a.ox, a.oz), tri(ax, at, az, bx, b.y, bz, bx, bt, bz, a.ox, a.oz);       // outer face
    }
}

void road_walks(const RoadNetwork& n, size_t index, std::vector<float>& out, bool solid) {
    const RoadShape& s = n.roads[index];
    const long count = long(s.x.size()), last = count - 1;
    if (s.walk <= 0 || count < 2) return;
    auto wrap = [&](long i) { return size_t(s.closed ? ((i % last) + last) % last : std::clamp(i, 0L, last)); };
    std::vector<uint8_t> inside(size_t(count), 0);  // samples inside a junction: its own curbs go there
    for (const RoadJunction& j : n.junctions)
        for (auto [r, k] : j.on)
            if (r == index)
                for (long step = long(std::ceil(j.reach)), m = long(k) - step + 1; m < long(k) + step; m++)
                    if (s.closed || (m >= 0 && m <= last)) inside[wrap(m)] = 1;
    for (const double side : {1.0, -1.0}) {
        std::vector<Edge> line;
        for (long k = 0; k <= count; k++) {  // one past the end: closes the last run
            if (k == count || inside[size_t(k)]) {
                if (line.size() >= 2) band(line, s.walk, out, solid);
                line.clear();
                continue;
            }
            const size_t a = wrap(k - 1), b = wrap(k + 1);
            const double tx = s.x[b] - s.x[a], tz = s.z[b] - s.z[a], tl = std::max(std::hypot(tx, tz), 1e-9);
            const double ox = -tz / tl * side, oz = tx / tl * side;  // left of the road, then right
            line.push_back({s.x[size_t(k)] + ox * s.half, s.z[size_t(k)] + oz * s.half, ox, oz, s.y[size_t(k)]});
        }
    }
}

void junction_walks(const RoadJunction& j, std::vector<float>& out, bool solid) {
    if (j.walk <= 0) return;
    for (const std::vector<double>& c : j.curbs) {
        const size_t count = c.size() / 2;
        std::vector<Edge> line;
        for (size_t k = 0; k < count; k++) {  // outward: right of the way the outline goes (it turns counterclockwise)
            const size_t a = k ? k - 1 : 0, b = std::min(k + 1, count - 1);
            const double tx = c[b * 2] - c[a * 2], tz = c[b * 2 + 1] - c[a * 2 + 1], tl = std::max(std::hypot(tx, tz), 1e-9);
            line.push_back({c[k * 2], c[k * 2 + 1], tz / tl, -tx / tl, j.y});
        }
        band(line, j.walk, out, solid);
    }
}

}  // namespace

void build_walks(RoadNetwork& n) {
    n.walk.clear(), n.walk_solid.clear();
    for (size_t i = 0; i < n.roads.size(); i++) road_walks(n, i, n.walk, false), road_walks(n, i, n.walk_solid, true);
    for (const RoadJunction& j : n.junctions) junction_walks(j, n.walk, false), junction_walks(j, n.walk_solid, true);
}

std::vector<float> walk_in(const RoadNetwork& n, double x0, double z0, double size) {
    std::vector<float> out;
    const std::vector<float>& w = n.walk_solid;
    for (size_t t = 0; t + 9 <= w.size(); t += 9) {
        const double x = (w[t] + w[t + 3] + w[t + 6]) / 3, z = (w[t + 2] + w[t + 5] + w[t + 8]) / 3;
        if (x >= x0 && x < x0 + size && z >= z0 && z < z0 + size) out.insert(out.end(), w.begin() + long(t), w.begin() + long(t + 9));
    }
    return out;
}
