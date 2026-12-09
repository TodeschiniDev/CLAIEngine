// fit_boxes: the model in small cubes, joined into a few boxes (declared in collision_mesh.h).
#include "collision_mesh.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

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

// Two boxes touch when no axis has a gap between them (2 cm of slack): joining across a gap would close it.
bool touch(const float* a, const float* b) {
    for (int k = 0; k < 3; k++)
        if (std::fabs(a[k] - b[k]) > a[3 + k] + b[3 + k] + 0.02f) return false;
    return true;
}

// Joins two touching boxes when the box around both is at most 30% bigger than the two, or is thin both ways
// across (at most 30 cm: a round pole cut in slices becomes one box), until no pair joins. A door stays open.
void merge(std::vector<float>& b) {
    auto volume = [](const float* x) { return 8 * x[3] * x[4] * x[5]; };
    for (bool joined = true; joined;) {
        joined = false;
        for (size_t i = 0; i < b.size() && !joined; i += 6)
            for (size_t j = i + 6; j < b.size() && !joined; j += 6) {
                if (!touch(&b[i], &b[j])) continue;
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

bool inside_bigger(const std::vector<float>& b, size_t self, const float p[3]) {
    const float own = b[self + 3] * b[self + 4] * b[self + 5];
    for (size_t j = 0; j + 5 < b.size(); j += 6) {
        if (j == self || b[j + 3] * b[j + 4] * b[j + 5] <= own) continue;
        bool in = true;
        for (int k = 0; k < 3 && in; k++) in = std::fabs(p[k] - b[j + k]) <= b[j + 3 + k] + 0.01f;
        if (in) return true;
    }
    return false;
}

// A strip on the face of a bigger box (trim, frame, skirting): at most 6 cm thick on one axis, and 5 cm past its
// back face along that axis it is all inside bigger boxes. Left out: the player would not feel it.
bool decoration(const std::vector<float>& b, size_t i) {
    const float* x = &b[i];
    for (int k = 0; k < 3; k++) {
        if (x[3 + k] * 2 > 0.06f) continue;
        const int u = (k + 1) % 3, w = (k + 2) % 3;
        const int nu = 1 + int(x[3 + u] * 2 / 0.05f), nw = 1 + int(x[3 + w] * 2 / 0.05f);
        for (float side : {-1.0f, 1.0f}) {
            bool all = true;
            for (int a = 0; a <= nu && all; a++)
                for (int c = 0; c <= nw && all; c++) {
                    float p[3];
                    p[k] = x[k] + side * (x[3 + k] + 0.05f);
                    p[u] = x[u] - x[3 + u] + 0.01f + (x[3 + u] * 2 - 0.02f) * float(a) / float(nu);
                    p[w] = x[w] - x[3 + w] + 0.01f + (x[3 + w] * 2 - 0.02f) * float(c) / float(nw);
                    all = inside_bigger(b, i, p);
                }
            if (all) return true;
        }
    }
    return false;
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
        auto floor_bit = [&](size_t i) {  // a sill or a base plate at most 10 cm tall: the player steps over it
            return high[1] - low[1] > 0.5f && all[i + 1] + all[i + 4] <= low[1] + 0.1f;
        };
        for (size_t i = 0; i + 5 < all.size(); i += 6)  // small bits (handles, screws), trims and sills left out
            if (std::max({all[i + 3], all[i + 4], all[i + 5]}) * 2 >= 0.2f && !decoration(all, i) && !floor_bit(i))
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
