#include "road.h"
#include "road_heights.h"
#include "road_junctions.h"
#include "road_walk.h"
#include "terrain.h"
#include "world.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace {

double smoothstep01(double t) {
    t = std::clamp(t, 0.0, 1.0);
    return t * t * (3 - 2 * t);
}

// Point at t (0 to 1) of the curve from point i to the next one (the first one, after the last of a loop).
void piece_point(const Road& r, size_t i, double t, double& x, double& z) {
    const size_t n = r.points.size();
    double h0x, h0z, h1x, h1z;
    road_handle(r, i, h0x, h0z), road_handle(r, (i + 1) % n, h1x, h1z);
    const RoadPoint &a = r.points[i], &b = r.points[(i + 1) % n];
    const double c1x = a.x + h0x, c1z = a.z + h0z, c2x = b.x - h1x, c2z = b.z - h1z, u = 1 - t;
    x = u * u * u * a.x + 3 * u * u * t * c1x + 3 * u * t * t * c2x + t * t * t * b.x;
    z = u * u * u * a.z + 3 * u * u * t * c1z + 3 * u * t * t * c2z + t * t * t * b.z;
}

size_t pieces(const Road& r) { return r.closed && r.points.size() >= 3 ? r.points.size() : r.points.size() - 1; }

// The middle line of the road every meter (x, z), from its Bezier curves. A loop ends exactly where it began.
void middle_line(const Road& r, std::vector<double>& xs, std::vector<double>& zs) {
    std::vector<double> px, pz;  // the curves in small straight steps first
    for (size_t i = 0; i < pieces(r); i++)
        for (int s = i ? 1 : 0; s <= 32; s++) {
            double x, z;
            piece_point(r, i, s / 32.0, x, z);
            px.push_back(x), pz.push_back(z);
        }
    xs = {px[0]}, zs = {pz[0]};
    double carry = 0;  // walked since the last sample
    for (size_t k = 1; k < px.size(); k++) {
        const double dx = px[k] - px[k - 1], dz = pz[k] - pz[k - 1], len = std::sqrt(dx * dx + dz * dz);
        double at = 1 - carry;
        while (at <= len) {
            xs.push_back(px[k - 1] + dx * at / len), zs.push_back(pz[k - 1] + dz * at / len);
            at += 1;
        }
        carry = len - (at - 1);
    }
    const double left = std::hypot(xs.back() - px.back(), zs.back() - pz.back());
    if (left > 0.5 || (left > 0.05 && !(r.closed && r.points.size() >= 3))) xs.push_back(px.back()), zs.push_back(pz.back());
    else xs.back() = px.back(), zs.back() = pz.back();  // the end lands exactly on the last point
}

// The closest point of the road's middle line within reach: distance and road height there. False = too far.
// On the banks every stretch within reach counts, the closer to its flat edge the more (right at the edge, only the
// closest): with the closest point alone, the ground inside a climbing curve jumped from one arm's height to the other's.
// The distance too, away from the flat edge, is shared: as near as the straight road that would weigh as much (sum of
// length / r^3). With the closest point alone, the middle between two arms was a sharp ridge, and the ground's grid
// made steps of it.
bool closest(const RoadShape& s, double x, double z, double& distance, double& height) {
    double best = 1e30, sum = 0, weights = 0, near = 0;
    const double inner = s.half + s.walk + ROAD_SHOULDER, reach = inner + s.bank * ROAD_BANK_HEIGHT;
    for (size_t g = 0; g * 4 < s.box.size(); g++) {
        const double* b = &s.box[g * 4];
        if (x < b[0] || z < b[1] || x > b[2] || z > b[3]) continue;
        const size_t from = g * ROAD_GROUP, to = std::min(from + ROAD_GROUP, s.x.size() - 1);
        for (size_t k = from; k < to; k++) {
            const double ax = s.x[k], az = s.z[k], dx = s.x[k + 1] - ax, dz = s.z[k + 1] - az;
            const double len2 = dx * dx + dz * dz;
            const double t = len2 > 0 ? std::clamp(((x - ax) * dx + (z - az) * dz) / len2, 0.0, 1.0) : 0;
            const double ex = ax + dx * t - x, ez = az + dz * t - z, d2 = ex * ex + ez * ez, y = s.y[k] + (s.y[k + 1] - s.y[k]) * t;
            if (d2 < best) best = d2, height = y;
            if (d2 <= inner * inner || d2 >= reach * reach) continue;
            const double d = std::sqrt(d2), off = d - inner, fade = (reach - d) / (reach - inner);  // gone at the reach: nothing pops in
            const double w = fade * fade / (off * off + 1e-9);
            sum += w * y, weights += w;
            const double edge = std::min((reach - d) / (0.3 * reach), 1.0);
            near += std::sqrt(len2) * edge * edge * (3 - 2 * edge) / (d2 * d);
        }
    }
    distance = std::sqrt(best);
    if (distance >= reach) return false;
    if (distance > inner && weights > 0) {
        height = sum / weights;
        const double shared = near > 0 ? std::sqrt(2 / near) : reach;  // a straight road: its distance
        distance += (std::clamp(shared, inner, reach) - distance) * smoothstep01((distance - inner) / 4);
    }
    return true;
}

// The ground 'off' meters out of the flat part at height 'flat': cut or filled at a constant slope (1.5 up in 'bank'
// meters), rounded at the foot and where it meets the natural ground, all natural at the bank's reach. (A width that
// followed the height difference made ridges wherever that difference changed fast.)
double banked(double flat, double natural, double off, double bank) {
    const double difference = natural - flat, reach = bank * ROAD_BANK_HEIGHT;
    const double up = (std::sqrt(off * off + 1) - 1) * 1.5 / bank;  // how far from 'flat' the slope is here
    const double ratio = up > 0 ? difference / up : 0, steep = ratio * ratio;
    const double limited = up > 0 ? difference / std::sqrt(std::sqrt(1 + steep * steep)) : 0;
    return flat + limited + (difference - limited) * smoothstep01(off / reach);
}

double one_road(const RoadShape& s, double x, double z, double ground) {
    double d, ry;
    if (s.x.size() < 2 || !closest(s, x, z, d, ry)) return ground;
    const double inner = s.half + s.walk + ROAD_SHOULDER;
    if (d <= inner) return ry;
    return banked(ry, ground, d - inner, s.bank);
}

// A junction is flat at its height out to its reach and the shoulder, then banks down like a road.
double one_junction(const RoadJunction& j, double x, double z, double ground) {
    const double d = std::hypot(x - j.x, z - j.z), inner = j.radius + j.walk + ROAD_SHOULDER;
    if (d > inner + j.bank * ROAD_BANK_HEIGHT) return ground;
    if (d <= inner) return j.y;
    return banked(j.y, ground, d - inner, j.bank);
}

}  // namespace

double road_sidewalk(const Road& r) { return r.sidewalk >= 0 ? r.sidewalk : r.kind == "street" ? 2.0 : 0.0; }
double road_climb(const Road& r) { return r.climb > 0 ? r.climb : 8; }
double road_bank(const Road& r) { return r.bank > 0 ? r.bank : 1.5; }
double road_climb_of(const std::string& kind) { return kind == "dirt" ? 18 : kind == "street" ? 12 : 8; }

size_t road_pieces(const Road& r) { return r.points.size() < 2 ? 0 : pieces(r); }
void road_piece_point(const Road& r, size_t piece, double t, double& x, double& z) { piece_point(r, piece, t, x, z); }

void road_middle(const Road& r, std::vector<double>& xs, std::vector<double>& zs) {
    xs.clear(), zs.clear();
    if (r.points.size() >= 2) middle_line(r, xs, zs);
}

size_t road_piece_near(const Road& r, double x, double z, double& distance, double* near_x, double* near_z) {
    size_t best = 0;
    distance = 1e30;
    for (size_t i = 0; r.points.size() >= 2 && i < pieces(r); i++) {
        double ax = 0, az = 0;
        for (int s = 0; s <= 64; s++) {  // the curve in 64 straight steps; the closest point of each step
            double bx, bz;
            piece_point(r, i, s / 64.0, bx, bz);
            if (s) {
                const double dx = bx - ax, dz = bz - az, len2 = dx * dx + dz * dz;
                const double t = len2 > 0 ? std::clamp(((x - ax) * dx + (z - az) * dz) / len2, 0.0, 1.0) : 0;
                const double px = ax + dx * t, pz = az + dz * t;
                if (const double d = std::hypot(px - x, pz - z); d < distance) {
                    distance = d, best = i;
                    if (near_x) *near_x = px, *near_z = pz;
                }
            }
            ax = bx, az = bz;
        }
    }
    return best;
}

void road_handle(const Road& r, size_t i, double& hx, double& hz) {
    const RoadPoint& p = r.points[i];
    if (p.manual) {
        hx = p.hx, hz = p.hz;
        return;
    }
    const size_t n = r.points.size();
    if (r.closed && n >= 3) {  // a loop: every point is a middle point
        const RoadPoint &a = r.points[(i + n - 1) % n], &b = r.points[(i + 1) % n];
        hx = (b.x - a.x) / 6, hz = (b.z - a.z) / 6;
        return;
    }
    const size_t a = i ? i - 1 : 0, b = std::min(i + 1, n - 1);
    const double scale = (b - a == 2) ? 6.0 : 3.0;  // middle points: half the span between neighbors, over 3
    hx = (r.points[b].x - r.points[a].x) / scale, hz = (r.points[b].z - r.points[a].z) / scale;
}

std::shared_ptr<const RoadNetwork> build_roads(const TerrainConfig& base, const std::vector<Road>& roads, uint64_t version) {
    auto n = std::make_shared<RoadNetwork>();
    n->version = version;
    std::vector<RoadShape> shapes;
    for (const Road& r : roads) {
        if (r.points.size() < 2) continue;
        RoadShape s;
        s.name = r.name, s.kind = r.kind, s.half = r.width / 2, s.walk = road_sidewalk(r), s.closed = r.closed && r.points.size() >= 3;
        s.climb = road_climb(r) / 100, s.bank = road_bank(r);
        middle_line(r, s.x, s.z);
        shapes.push_back(std::move(s));
    }
    n->junctions = find_junctions(shapes);
    reach_junctions(shapes, n->junctions);
    for (RoadJunction& j : n->junctions) {
        shape_junction(j, shapes);
        double banks = 0;
        for (auto [r, k] : j.on) j.walk = std::max(j.walk, shapes[r].walk), banks += shapes[r].bank;
        j.bank = banks / double(j.on.size());
    }
    junction_heights(base, shapes, n->junctions);
    TerrainConfig ground = base;  // the terrain with the roads built so far (and all the junctions)
    for (size_t index = 0; index < shapes.size(); index++) {
        RoadShape& s = shapes[index];
        ground.roads = n;
        const size_t count = s.x.size();
        std::vector<double> natural(count);
        for (size_t k = 0; k < count; k++) natural[k] = terrain_height(ground, s.x[k], s.z[k]);
        s.y.assign(count, 0);
        std::vector<uint8_t> pinned(count, 0);  // at its junctions the road is at the junction's height
        for (const RoadJunction& j : n->junctions)
            for (auto [r, k] : j.on) {
                if (r != index) continue;
                for (size_t m = 0; m < count; m++)
                    if (std::hypot(s.x[m] - j.x, s.z[m] - j.z) <= j.radius + j.walk + ROAD_SHOULDER) s.y[m] = j.y, pinned[m] = 1;
            }
        road_profile(natural, pinned, s.y, s.closed, s.climb);
        const double reach = s.half + s.walk + ROAD_SHOULDER + s.bank * ROAD_BANK_HEIGHT;
        for (size_t from = 0; from + 1 < count; from += ROAD_GROUP) {
            double b[4] = {1e30, 1e30, -1e30, -1e30};
            for (size_t k = from; k <= std::min(from + ROAD_GROUP, count - 1); k++)
                b[0] = std::min(b[0], s.x[k]), b[1] = std::min(b[1], s.z[k]), b[2] = std::max(b[2], s.x[k]), b[3] = std::max(b[3], s.z[k]);
            s.box.insert(s.box.end(), {b[0] - reach, b[1] - reach, b[2] + reach, b[3] + reach});
        }
        n->roads.push_back(s);
    }
    build_walks(*n);
    return n;
}

double road_ground(const RoadNetwork& n, double x, double z, double natural, double firm) {
    for (const RoadJunction& j : n.junctions)
        if (std::hypot(x - j.x, z - j.z) <= j.radius + j.walk + ROAD_SHOULDER) return j.y;
    double best = 1e30, flat = 0;
    for (const RoadShape& s : n.roads)
        if (double d, ry; s.x.size() >= 2 && closest(s, x, z, d, ry) && d <= s.half + s.walk + ROAD_SHOULDER && d < best) best = d, flat = ry;
    if (best < 1e30) return flat;
    double g = natural;
    for (const RoadShape& s : n.roads) g = one_road(s, x, z, g);
    for (const RoadJunction& j : n.junctions) g = one_junction(j, x, z, g);
    if (firm <= 0 || g == natural) return g;
    double beside = 1e30;  // to the nearest flat edge
    for (const RoadShape& s : n.roads)
        if (double d, y; s.x.size() >= 2 && closest(s, x, z, d, y)) beside = std::min(beside, d - s.half - s.walk - ROAD_SHOULDER);
    for (const RoadJunction& j : n.junctions) beside = std::min(beside, std::hypot(x - j.x, z - j.z) - j.radius - j.walk - ROAD_SHOULDER);
    return g + (natural - g) * firm * smoothstep01(beside / 3);
}

bool on_road(const RoadNetwork& n, double x, double z) {
    for (const RoadShape& s : n.roads) {
        double d, y;
        if (s.x.size() >= 2 && closest(s, x, z, d, y) && d <= s.half + s.walk + ROAD_SHOULDER) return true;
    }
    for (const RoadJunction& j : n.junctions)
        if (std::hypot(x - j.x, z - j.z) <= j.radius + j.walk + ROAD_SHOULDER) return true;
    return false;
}

std::vector<std::pair<int, int>> road_chunks(const RoadNetwork* n, double chunk) {
    std::set<std::pair<int, int>> out;
    if (n)
        for (const RoadShape& s : n->roads)
            for (size_t g = 0; g * 4 < s.box.size(); g++) {
                const double* b = &s.box[g * 4];
                for (int cz = int(std::floor(b[1] / chunk)); cz <= int(std::floor(b[3] / chunk)); cz++)
                    for (int cx = int(std::floor(b[0] / chunk)); cx <= int(std::floor(b[2] / chunk)); cx++) out.insert({cx, cz});
            }
    return {out.begin(), out.end()};
}

uint64_t road_stamp(const RoadNetwork* n, int cx, int cz, double chunk) {
    if (!n) return 0;
    const double x0 = cx * chunk, z0 = cz * chunk, x1 = x0 + chunk, z1 = z0 + chunk;
    for (const RoadShape& s : n->roads)
        for (size_t g = 0; g * 4 < s.box.size(); g++) {
            const double* b = &s.box[g * 4];
            if (b[0] <= x1 && b[2] >= x0 && b[1] <= z1 && b[3] >= z0) return n->version;
        }
    return 0;
}

void set_roads(World& w, const std::vector<Road>& roads) {
    const std::shared_ptr<const RoadNetwork> old = w.terrain.roads;
    TerrainConfig base = w.terrain;
    base.roads = nullptr;
    std::shared_ptr<const RoadNetwork> next = roads.empty() ? nullptr : build_roads(base, roads, (old ? old->version : 0) + 1);
    w.roads = roads;
    if (old && next && old->roads.size() == next->roads.size() && old->junctions.size() == next->junctions.size()) {  // the same shapes: nothing to remake
        bool same = true;
        for (size_t i = 0; i < old->roads.size() && same; i++) {
            const RoadShape &a = old->roads[i], &b = next->roads[i];
            same = a.x == b.x && a.z == b.z && a.y == b.y && a.half == b.half && a.walk == b.walk && a.bank == b.bank && a.kind == b.kind;
        }
        if (same) return;
    }
    if (!old && !next) return;
    std::vector<std::pair<int, int>> chunks = road_chunks(old.get(), w.terrain.chunk), more = road_chunks(next.get(), w.terrain.chunk);
    chunks.insert(chunks.end(), more.begin(), more.end());
    w.terrain.roads = next;
    if (w.terrain.enabled) refresh_chunks(w, chunks);
}
