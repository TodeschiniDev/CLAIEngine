#include "collision_mesh.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <sstream>
#include <tuple>

std::string write_collision(const CollisionMesh& c, const std::string& comment) {
    std::string s = "-- " + comment + "\n";
    char b[128];
    if (!c.boxes.empty()) {
        s += "boxes " + std::to_string(c.boxes.size() / 6) + "\n";
        for (size_t i = 0; i + 5 < c.boxes.size(); i += 6) {
            const float* x = &c.boxes[i];
            std::snprintf(b, sizeof b, "%.3f %.3f %.3f %.3f %.3f %.3f\n", x[0], x[1], x[2], x[3], x[4], x[5]);
            s += b;
        }
        return s;
    }
    s += "points " + std::to_string(c.points.size() / 3) + "\n";
    for (size_t i = 0; i + 2 < c.points.size(); i += 3) {
        std::snprintf(b, sizeof b, "%.4f %.4f %.4f\n", c.points[i], c.points[i + 1], c.points[i + 2]);
        s += b;
    }
    s += "triangles " + std::to_string(c.triangles.size() / 3) + "\n";
    for (size_t i = 0; i + 2 < c.triangles.size(); i += 3)
        s += std::to_string(c.triangles[i]) + " " + std::to_string(c.triangles[i + 1]) + " " + std::to_string(c.triangles[i + 2]) + "\n";
    return s;
}

std::string read_collision(const std::string& text, CollisionMesh& out) {
    std::istringstream in(text);
    std::string line, word;
    std::getline(in, line);  // comment
    size_t n = 0, m = 0;
    if (!(in >> word >> n)) return "falta 'boxes N' ou 'points N'";
    if (word == "boxes") {
        out.boxes.resize(n * 6);
        for (float& v : out.boxes) {
            double d;
            if (!(in >> d)) return "caixas incompletas";
            v = float(d);
        }
        for (size_t i = 0; i < n; i++)
            for (int k = 3; k < 6; k++)
                if (out.boxes[i * 6 + k] <= 0) return "caixa sem tamanho";
        return "";
    }
    if (word != "points") return "falta 'boxes N' ou 'points N'";
    out.points.resize(n * 3);
    for (float& v : out.points) {
        double d;
        if (!(in >> d)) return "pontos incompletos";
        v = float(d);
    }
    if (!(in >> word >> m) || word != "triangles") return "falta 'triangles M'";
    out.triangles.resize(m * 3);
    for (uint32_t& t : out.triangles)
        if (!(in >> t) || t >= n) return "triangulo com ponto que nao existe";
    return "";
}

CollisionMesh weld(const std::vector<float>& points, const std::vector<uint32_t>& triangles) {
    CollisionMesh c;
    std::map<std::tuple<long, long, long>, uint32_t> seen;  // position in half millimeters -> point
    std::vector<uint32_t> to(points.size() / 3);
    for (size_t i = 0; i < to.size(); i++) {
        const auto key = std::make_tuple(std::lround(points[i * 3] * 2000.0), std::lround(points[i * 3 + 1] * 2000.0),
                                         std::lround(points[i * 3 + 2] * 2000.0));
        auto it = seen.find(key);
        if (it == seen.end()) {
            it = seen.emplace(key, uint32_t(c.points.size() / 3)).first;
            c.points.insert(c.points.end(), {points[i * 3], points[i * 3 + 1], points[i * 3 + 2]});
        }
        to[i] = it->second;
    }
    for (size_t i = 0; i + 2 < triangles.size(); i += 3) {
        const uint32_t a = to[triangles[i]], b = to[triangles[i + 1]], d = to[triangles[i + 2]];
        if (a != b && b != d && a != d) c.triangles.insert(c.triangles.end(), {a, b, d});
    }
    return c;
}

namespace {

// The model in cubes: 1 = solid (touched by a triangle, or closed inside), 0 = empty.
struct Grid {
    float origin[3], cell;
    int n[3];
    std::vector<uint8_t> solid;
    size_t at(int x, int y, int z) const { return (size_t(z) * n[1] + y) * n[0] + x; }
};

// Thickens (out = true) or thins the solid by 'by' cubes, one direction at a time (a cube's neighborhood).
void grow(Grid& g, int by, bool out) {
    for (int axis = 0; axis < 3; axis++) {
        std::vector<uint8_t> next(g.solid.size());
        for (int z = 0; z < g.n[2]; z++)
            for (int y = 0; y < g.n[1]; y++)
                for (int x = 0; x < g.n[0]; x++) {
                    bool any = false, all = true;
                    for (int d = -by; d <= by; d++) {
                        int q[3] = {x, y, z};
                        q[axis] += d;
                        const bool solid = q[axis] >= 0 && q[axis] < g.n[axis] && g.solid[g.at(q[0], q[1], q[2])];
                        any = any || solid, all = all && solid;
                    }
                    next[g.at(x, y, z)] = out ? any : all;
                }
        g.solid.swap(next);
    }
}

Grid voxels(const CollisionMesh& m, const float low[3], const float high[3], float cell) {
    Grid g;
    g.cell = cell;
    for (int k = 0; k < 3; k++) {
        g.origin[k] = low[k] - cell * 3.5f;  // empty layers around: outside connects all the way, even thickened
        g.n[k] = int((high[k] - g.origin[k]) / cell) + 5;
    }
    g.solid.assign(size_t(g.n[0]) * g.n[1] * g.n[2], 0);
    auto mark = [&](const float p[3]) {
        int i[3];
        for (int k = 0; k < 3; k++) i[k] = std::clamp(int((p[k] - g.origin[k]) / cell), 0, g.n[k] - 1);
        g.solid[g.at(i[0], i[1], i[2])] = 1;
    };
    for (size_t t = 0; t + 2 < m.triangles.size(); t += 3) {
        const float *a = &m.points[m.triangles[t] * 3], *b = &m.points[m.triangles[t + 1] * 3], *c = &m.points[m.triangles[t + 2] * 3];
        float longest = 0;
        for (int k = 0; k < 3; k++)
            longest = std::max({longest, std::fabs(b[k] - a[k]), std::fabs(c[k] - a[k]), std::fabs(c[k] - b[k])});
        const int steps = std::max(1, int(std::ceil(longest / (cell * 0.5f))));
        for (int i = 0; i <= steps; i++)
            for (int j = 0; i + j <= steps; j++) {
                const float u = float(i) / steps, v = float(j) / steps;
                const float p[3] = {a[0] + (b[0] - a[0]) * u + (c[0] - a[0]) * v, a[1] + (b[1] - a[1]) * u + (c[1] - a[1]) * v,
                                    a[2] + (b[2] - a[2]) * u + (c[2] - a[2]) * v};
                mark(p);
            }
    }
    // Inside: every empty cube that the outside cannot reach. Models are rarely closed (a wall is two faces
    // with open edges), so the surface is first thickened by 2 cubes (gaps up to 10 cm close), filled, and
    // thinned back by 2 cubes.
    const std::vector<uint8_t> surface = g.solid;
    grow(g, 2, true);
    std::vector<uint8_t> outside(g.solid.size(), 0);
    std::vector<std::array<int, 3>> todo = {{0, 0, 0}};
    outside[0] = 1;
    while (!todo.empty()) {
        const auto [x, y, z] = todo.back();
        todo.pop_back();
        const int next[6][3] = {{x - 1, y, z}, {x + 1, y, z}, {x, y - 1, z}, {x, y + 1, z}, {x, y, z - 1}, {x, y, z + 1}};
        for (const auto& q : next) {
            if (q[0] < 0 || q[1] < 0 || q[2] < 0 || q[0] >= g.n[0] || q[1] >= g.n[1] || q[2] >= g.n[2]) continue;
            const size_t i = g.at(q[0], q[1], q[2]);
            if (g.solid[i] || outside[i]) continue;
            outside[i] = 1;
            todo.push_back({q[0], q[1], q[2]});
        }
    }
    for (size_t i = 0; i < g.solid.size(); i++) g.solid[i] = !outside[i];
    grow(g, 2, false);
    for (size_t i = 0; i < g.solid.size(); i++) g.solid[i] = g.solid[i] || surface[i];
    return g;
}

// Joins the solid cubes into boxes: from the first free cube, as far as it goes along x, then whole rows up
// (y), then whole layers (z). Each box spans the centers of its end cubes: a flat face lands where it is.
std::vector<float> join(Grid& g) {
    std::vector<float> boxes;
    auto free = [&](int x, int y, int z) { return g.solid[g.at(x, y, z)] == 1; };
    for (int z = 0; z < g.n[2]; z++)
        for (int y = 0; y < g.n[1]; y++)
            for (int x = 0; x < g.n[0]; x++) {
                if (!free(x, y, z)) continue;
                int x1 = x, y1 = y, z1 = z;
                while (x1 + 1 < g.n[0] && free(x1 + 1, y, z)) x1++;
                auto row = [&](int yy, int zz) {
                    for (int i = x; i <= x1; i++)
                        if (!free(i, yy, zz)) return false;
                    return true;
                };
                while (y1 + 1 < g.n[1] && row(y1 + 1, z)) y1++;
                auto layer = [&](int zz) {
                    for (int j = y; j <= y1; j++)
                        if (!row(j, zz)) return false;
                    return true;
                };
                while (z1 + 1 < g.n[2] && layer(z1 + 1)) z1++;
                for (int k = z; k <= z1; k++)
                    for (int j = y; j <= y1; j++)
                        for (int i = x; i <= x1; i++) g.solid[g.at(i, j, k)] = 2;  // taken
                const int lo[3] = {x, y, z}, hi[3] = {x1, y1, z1};
                for (int k = 0; k < 3; k++)
                    boxes.push_back(g.origin[k] + (float(lo[k] + hi[k]) / 2 + 0.5f) * g.cell);
                for (int k = 0; k < 3; k++)
                    boxes.push_back(std::max(float(hi[k] - lo[k]) * g.cell / 2, g.cell / 2));  // a single cube: half a cube
            }
    return boxes;
}

// Joins two boxes when the box around both is at most 30% bigger than the two, or is thin both ways across (at
// most 30 cm: a round pole cut in slices becomes one box), until no pair joins. A wall with a door keeps it.
void merge(std::vector<float>& b) {
    auto volume = [](const float* x) { return 8 * x[3] * x[4] * x[5]; };
    for (bool joined = true; joined;) {
        joined = false;
        for (size_t i = 0; i < b.size() && !joined; i += 6)
            for (size_t j = i + 6; j < b.size() && !joined; j += 6) {
                float both[6];
                for (int k = 0; k < 3; k++) {
                    const float lo = std::min(b[i + k] - b[i + 3 + k], b[j + k] - b[j + 3 + k]);
                    const float hi = std::max(b[i + k] + b[i + 3 + k], b[j + k] + b[j + 3 + k]);
                    both[k] = (lo + hi) / 2, both[3 + k] = (hi - lo) / 2;
                }
                float sides[3] = {both[3], both[4], both[5]};
                std::sort(sides, sides + 3);
                const bool pole = sides[1] <= 0.15f;
                if (!pole && volume(both) > 1.3f * (volume(&b[i]) + volume(&b[j]))) continue;
                std::copy(both, both + 6, b.begin() + long(i));
                b.erase(b.begin() + long(j), b.begin() + long(j) + 6);
                joined = true;
            }
    }
}

}  // namespace

CollisionMesh fit_boxes(const CollisionMesh& m, int most) {
    CollisionMesh out;
    if (m.points.empty() || m.triangles.empty()) return out;
    float low[3] = {1e30f, 1e30f, 1e30f}, high[3] = {-1e30f, -1e30f, -1e30f};
    for (size_t i = 0; i + 2 < m.points.size(); i += 3)
        for (int k = 0; k < 3; k++) low[k] = std::min(low[k], m.points[i + k]), high[k] = std::max(high[k], m.points[i + k]);
    const float size = std::max({high[0] - low[0], high[1] - low[1], high[2] - low[2]});
    std::vector<float> kept;
    for (float cell = std::max(0.05f, size / 256); cell <= std::max(0.8f, size / 4); cell *= 2) {
        Grid g = voxels(m, low, high, cell);
        std::vector<float> all = join(g);
        for (size_t i = 0; i + 5 < all.size(); i += 6)  // never past the model (big cubes stick out)
            for (int k = 0; k < 3; k++) {
                const float lo = std::max(all[i + k] - all[i + 3 + k], low[k]), hi = std::min(all[i + k] + all[i + 3 + k], high[k]);
                all[i + k] = (lo + hi) / 2, all[i + 3 + k] = std::max((hi - lo) / 2, 0.025f);
            }
        merge(all);
        kept.clear();
        for (size_t i = 0; i + 5 < all.size(); i += 6)
            if (std::max({all[i + 3], all[i + 4], all[i + 5]}) * 2 >= 0.2f)  // small bits (handles, screws) left out
                kept.insert(kept.end(), all.begin() + long(i), all.begin() + long(i) + 6);
        if (kept.size() / 6 <= size_t(most)) break;
    }
    if (kept.size() / 6 > size_t(most)) {  // still too many: the biggest ones
        std::vector<size_t> order(kept.size() / 6);
        for (size_t i = 0; i < order.size(); i++) order[i] = i;
        auto volume = [&](size_t i) { return kept[i * 6 + 3] * kept[i * 6 + 4] * kept[i * 6 + 5]; };
        std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return volume(a) > volume(b); });
        std::vector<float> best;
        for (int i = 0; i < most; i++) best.insert(best.end(), kept.begin() + long(order[i] * 6), kept.begin() + long(order[i] * 6) + 6);
        kept = best;
    }
    if (kept.empty())  // only small bits: one box around it all
        for (int k = 0; k < 6; k++) kept.push_back(k < 3 ? (low[k] + high[k]) / 2 : std::max((high[k - 3] - low[k - 3]) / 2, 0.025f));
    out.boxes = kept;
    return out;
}
