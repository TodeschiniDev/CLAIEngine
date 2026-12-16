#include "drape.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace {

struct Ground {  // the heights at the corners of the terrain's grid, each asked once
    const TerrainConfig& c;
    const double step = c.chunk / (c.samples - 1);
    std::map<std::pair<long, long>, double> known;
    double corner(long i, long j) {
        const auto [it, fresh] = known.try_emplace({i, j}, 0.0);
        if (fresh) it->second = terrain_height(c, double(i) * step, double(j) * step);
        return it->second;
    }
    // On the triangle of cell i, j that holds the point (the cell's diagonal goes from its +x corner to its +z one).
    double in_cell(long i, long j, double u, double v, bool far) {
        const double b = corner(i + 1, j), d = corner(i, j + 1);
        if (!far) return corner(i, j) * (1 - u - v) + b * u + d * v;
        return corner(i + 1, j + 1) * (u + v - 1) + b * (1 - v) + d * (1 - u);
    }
};

Vertex between(const Vertex& a, const Vertex& b, float t) {
    Vertex v = a;
    for (int i = 0; i < 3; i++) {
        v.pos[i] += (b.pos[i] - a.pos[i]) * t, v.normal[i] += (b.normal[i] - a.normal[i]) * t, v.color[i] += (b.color[i] - a.color[i]) * t;
        if (i < 2) v.uv[i] += (b.uv[i] - a.uv[i]) * t;
    }
    return v;
}

// The part of a convex shape where ax * x + az * z <= limit (keep = 1) or >= limit (keep = -1).
std::vector<Vertex> cut(const std::vector<Vertex>& shape, double ax, double az, double limit, double keep) {
    std::vector<Vertex> out;
    for (size_t i = 0; i < shape.size(); i++) {
        const Vertex &a = shape[i], &b = shape[(i + 1) % shape.size()];
        const double da = (ax * a.pos[0] + az * a.pos[2] - limit) * keep, db = (ax * b.pos[0] + az * b.pos[2] - limit) * keep;
        if (da <= 0) out.push_back(a);
        if ((da < 0 && db > 0) || (da > 0 && db < 0)) out.push_back(between(a, b, float(da / (da - db))));
    }
    return out;
}

}  // namespace

double drawn_height(const TerrainConfig& c, double x, double z) {
    Ground g{c};
    const long i = long(std::floor(x / g.step)), j = long(std::floor(z / g.step));
    const double u = x / g.step - double(i), v = z / g.step - double(j);
    return g.in_cell(i, j, u, v, u + v > 1);
}

void drape(Mesh& m, const TerrainConfig& c, double lift) {
    constexpr double CLOSE = 0.02;  // off the right height by less than this: the triangle stays whole
    Ground g{c};
    std::vector<uint32_t> indices;
    for (size_t t = 0; t + 2 < m.indices.size(); t += 3) {
        const uint32_t corner[3] = {m.indices[t], m.indices[t + 1], m.indices[t + 2]};
        const std::vector<Vertex> whole{m.vertices[corner[0]], m.vertices[corner[1]], m.vertices[corner[2]]};
        double low[2] = {1e30, 1e30}, high[2] = {-1e30, -1e30};
        for (const Vertex& v : whole)
            for (int a = 0; a < 2; a++) low[a] = std::min(low[a], double(v.pos[a * 2])), high[a] = std::max(high[a], double(v.pos[a * 2]));
        std::vector<std::vector<Vertex>> parts;
        double worst = 0;
        for (long j = long(std::floor(low[1] / g.step)); double(j) * g.step < high[1]; j++)
            for (long i = long(std::floor(low[0] / g.step)); double(i) * g.step < high[0]; i++) {
                std::vector<Vertex> cell = cut(whole, 1, 0, double(i) * g.step, -1);
                cell = cut(cell, 1, 0, double(i + 1) * g.step, 1), cell = cut(cell, 0, 1, double(j) * g.step, -1), cell = cut(cell, 0, 1, double(j + 1) * g.step, 1);
                for (const bool far : {false, true}) {
                    std::vector<Vertex> part = cut(cell, 1, 1, double(i + j + 1) * g.step, far ? -1 : 1);
                    if (part.size() < 3) continue;
                    for (Vertex& v : part) {
                        const double y = g.in_cell(i, j, v.pos[0] / g.step - double(i), v.pos[2] / g.step - double(j), far) + lift;
                        worst = std::max(worst, std::fabs(y - v.pos[1])), v.pos[1] = float(y);
                    }
                    parts.push_back(std::move(part));
                }
            }
        if (worst < CLOSE) {
            indices.insert(indices.end(), corner, corner + 3);
            continue;
        }
        for (const std::vector<Vertex>& part : parts) {
            const uint32_t first = uint32_t(m.vertices.size());
            m.vertices.insert(m.vertices.end(), part.begin(), part.end());
            for (uint32_t k = 1; k + 1 < part.size(); k++) indices.insert(indices.end(), {first, first + k, first + k + 1});
        }
    }
    m.indices = std::move(indices);
}
