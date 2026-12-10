#include "road.h"
#include "road_junctions.h"
#include "terrain.h"
#include "world.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <sstream>

namespace {

double smoothstep01(double t) {
    t = std::clamp(t, 0.0, 1.0);
    return t * t * (3 - 2 * t);
}

// The middle line of the road every meter (x, z), from its Bezier curves.
void middle_line(const Road& r, std::vector<double>& xs, std::vector<double>& zs) {
    std::vector<double> px, pz;  // the curves in small straight steps first
    const size_t n = r.points.size(), pieces = r.closed && n >= 3 ? n : n - 1;
    for (size_t i = 0; i < pieces; i++) {
        double h0x, h0z, h1x, h1z;
        road_handle(r, i, h0x, h0z), road_handle(r, (i + 1) % n, h1x, h1z);
        const RoadPoint &a = r.points[i], &b = r.points[(i + 1) % n];
        const double c1x = a.x + h0x, c1z = a.z + h0z, c2x = b.x - h1x, c2z = b.z - h1z;
        for (int s = i ? 1 : 0; s <= 32; s++) {
            const double t = s / 32.0, u = 1 - t;
            px.push_back(u * u * u * a.x + 3 * u * u * t * c1x + 3 * u * t * t * c2x + t * t * t * b.x);
            pz.push_back(u * u * u * a.z + 3 * u * u * t * c1z + 3 * u * t * t * c2z + t * t * t * b.z);
        }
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
    if (std::hypot(xs.back() - px.back(), zs.back() - pz.back()) > 0.05) xs.push_back(px.back()), zs.push_back(pz.back());
}

// The closest point of the road's middle line within reach: distance and road height there. False = too far.
bool closest(const RoadShape& s, double x, double z, double& distance, double& height) {
    double best = 1e30;
    const double reach = s.half + ROAD_SHOULDER + ROAD_BANK;
    for (size_t g = 0; g * 4 < s.box.size(); g++) {
        const double* b = &s.box[g * 4];
        if (x < b[0] || z < b[1] || x > b[2] || z > b[3]) continue;
        const size_t from = g * ROAD_GROUP, to = std::min(from + ROAD_GROUP, s.x.size() - 1);
        for (size_t k = from; k < to; k++) {
            const double ax = s.x[k], az = s.z[k], dx = s.x[k + 1] - ax, dz = s.z[k + 1] - az;
            const double len2 = dx * dx + dz * dz;
            const double t = len2 > 0 ? std::clamp(((x - ax) * dx + (z - az) * dz) / len2, 0.0, 1.0) : 0;
            const double ex = ax + dx * t - x, ez = az + dz * t - z, d2 = ex * ex + ez * ez;
            if (d2 < best) best = d2, height = s.y[k] + (s.y[k + 1] - s.y[k]) * t;
        }
    }
    distance = std::sqrt(best);
    return distance < reach;
}

double one_road(const RoadShape& s, double x, double z, double ground) {
    double d, ry;
    if (s.x.size() < 2 || !closest(s, x, z, d, ry)) return ground;
    const double inner = s.half + ROAD_SHOULDER;
    if (d <= inner) return ry;
    const double bank = std::clamp(std::fabs(ground - ry) * 1.5, 1.0, ROAD_BANK);
    return ry + (ground - ry) * smoothstep01((d - inner) / bank);
}

// A junction is flat at its height out to its reach and the shoulder, then banks down like a road.
double one_junction(const RoadJunction& j, double x, double z, double ground) {
    const double d = std::hypot(x - j.x, z - j.z), inner = j.radius + ROAD_SHOULDER;
    if (d > inner + ROAD_BANK) return ground;
    if (d <= inner) return j.y;
    const double bank = std::clamp(std::fabs(ground - j.y) * 1.5, 1.0, ROAD_BANK);
    return j.y + (ground - j.y) * smoothstep01((d - inner) / bank);
}

}  // namespace

void road_middle(const Road& r, std::vector<double>& xs, std::vector<double>& zs) {
    xs.clear(), zs.clear();
    if (r.points.size() >= 2) middle_line(r, xs, zs);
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
        s.name = r.name, s.kind = r.kind, s.half = r.width / 2, s.closed = r.closed && r.points.size() >= 3;
        middle_line(r, s.x, s.z);
        shapes.push_back(std::move(s));
    }
    n->junctions = find_junctions(shapes);
    reach_junctions(shapes, n->junctions);
    for (RoadJunction& j : n->junctions) {  // its height: the natural ground around it, smoothed
        shape_junction(j, shapes);
        double sum = 0;
        for (int a = -1; a <= 1; a++)
            for (int b = -1; b <= 1; b++) sum += terrain_height(base, j.x + a * j.reach * 0.7, j.z + b * j.reach * 0.7);
        j.y = sum / 9;
    }
    TerrainConfig ground = base;  // the terrain with the roads built so far (and all the junctions)
    for (size_t index = 0; index < shapes.size(); index++) {
        RoadShape& s = shapes[index];
        ground.roads = n;
        const size_t count = s.x.size();
        std::vector<double> natural(count);
        for (size_t k = 0; k < count; k++) natural[k] = terrain_height(ground, s.x[k], s.z[k]);
        s.y.resize(count);
        for (size_t k = 0; k < count; k++) {  // smoothed over 8 m each way
            double sum = 0;
            int m = 0;
            for (long j = long(k) - 8; j <= long(k) + 8; j++)
                if (j >= 0 && j < long(count)) sum += natural[size_t(j)], m++;
            s.y[k] = sum / m;
        }
        std::vector<uint8_t> pinned(count, 0);  // at its junctions the road is at the junction's height
        for (const RoadJunction& j : n->junctions)
            for (auto [r, k] : j.on) {
                if (r != index) continue;
                for (size_t m = 0; m < count; m++) {
                    const double d = std::hypot(s.x[m] - j.x, s.z[m] - j.z);
                    if (d <= j.radius + ROAD_SHOULDER) s.y[m] = j.y, pinned[m] = 1;
                }
            }
        for (size_t k = 1; k < count; k++)
            if (!pinned[k]) s.y[k] = std::clamp(s.y[k], s.y[k - 1] - ROAD_CLIMB, s.y[k - 1] + ROAD_CLIMB);
        if (s.closed) s.y[count - 1] = s.y[0], pinned[count - 1] = 1;  // a loop meets itself at one height
        for (size_t k = count - 1; k-- > 0;)
            if (!pinned[k]) s.y[k] = std::clamp(s.y[k], s.y[k + 1] - ROAD_CLIMB, s.y[k + 1] + ROAD_CLIMB);
        const double reach = s.half + ROAD_SHOULDER + ROAD_BANK;
        for (size_t from = 0; from + 1 < count; from += ROAD_GROUP) {
            double b[4] = {1e30, 1e30, -1e30, -1e30};
            for (size_t k = from; k <= std::min(from + ROAD_GROUP, count - 1); k++)
                b[0] = std::min(b[0], s.x[k]), b[1] = std::min(b[1], s.z[k]), b[2] = std::max(b[2], s.x[k]), b[3] = std::max(b[3], s.z[k]);
            s.box.insert(s.box.end(), {b[0] - reach, b[1] - reach, b[2] + reach, b[3] + reach});
        }
        n->roads.push_back(s);
    }
    return n;
}

double road_ground(const RoadNetwork& n, double x, double z, double natural) {
    for (const RoadJunction& j : n.junctions)
        if (std::hypot(x - j.x, z - j.z) <= j.radius + ROAD_SHOULDER) return j.y;
    double best = 1e30, flat = 0;
    for (const RoadShape& s : n.roads)
        if (double d, ry; s.x.size() >= 2 && closest(s, x, z, d, ry) && d <= s.half + ROAD_SHOULDER && d < best) best = d, flat = ry;
    if (best < 1e30) return flat;
    double g = natural;
    for (const RoadShape& s : n.roads) g = one_road(s, x, z, g);
    for (const RoadJunction& j : n.junctions) g = one_junction(j, x, z, g);
    return g;
}

bool on_road(const RoadNetwork& n, double x, double z) {
    for (const RoadShape& s : n.roads) {
        double d, y;
        if (s.x.size() >= 2 && closest(s, x, z, d, y) && d <= s.half + ROAD_SHOULDER) return true;
    }
    for (const RoadJunction& j : n.junctions)
        if (std::hypot(x - j.x, z - j.z) <= j.radius + ROAD_SHOULDER) return true;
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

std::string road_path(const std::string& name) { return "roads/" + name + ".road"; }

std::string write_road(const Road& r) {
    std::string s = "-- estrada feita pelo editor (pontos por onde passa; alca so quando arrastada)\nkind " + r.kind + "\n";
    char b[160];
    std::snprintf(b, sizeof b, "width %.2f\n", r.width);
    s += b;
    if (r.closed) s += "closed\n";
    for (const RoadPoint& p : r.points) {
        if (p.manual) std::snprintf(b, sizeof b, "point %.2f %.2f %.2f %.2f\n", p.x, p.z, p.hx, p.hz);
        else std::snprintf(b, sizeof b, "point %.2f %.2f\n", p.x, p.z);
        s += b;
    }
    return s;
}

std::string read_road(const std::string& text, Road& out) {
    std::istringstream in(text);
    std::string line;
    out.points.clear(), out.closed = false;
    while (std::getline(in, line)) {
        std::istringstream l(line);
        std::string word;
        if (!(l >> word) || word.rfind("--", 0) == 0) continue;
        if (word == "kind") {
            l >> out.kind;
        } else if (word == "width") {
            if (!(l >> out.width) || out.width <= 0) return "largura estranha: " + line;
        } else if (word == "closed") {
            out.closed = true;
        } else if (word == "point") {
            RoadPoint p;
            if (!(l >> p.x >> p.z)) return "ponto sem x z: " + line;
            if (l >> p.hx >> p.hz) p.manual = true;
            out.points.push_back(p);
        } else {
            return "linha desconhecida: " + line;
        }
    }
    if (out.kind != "street" && out.kind != "highway" && out.kind != "dirt") return "tipo '" + out.kind + "' (street, highway, dirt)";
    return "";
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
            same = a.x == b.x && a.z == b.z && a.y == b.y && a.half == b.half && a.kind == b.kind;
        }
        if (same) return;
    }
    if (!old && !next) return;
    std::vector<std::pair<int, int>> chunks = road_chunks(old.get(), w.terrain.chunk), more = road_chunks(next.get(), w.terrain.chunk);
    chunks.insert(chunks.end(), more.begin(), more.end());
    w.terrain.roads = next;
    if (w.terrain.enabled) refresh_chunks(w, chunks);
}
