// The roads' meshes (asphalt, junctions, sidewalks and curbs) and their pieces per terrain chunk.
#include "drape.h"
#include "terrain_draw.h"
#include <algorithm>
#include <cmath>

namespace {
const float *ROAD_STREET = TERRAIN_STREET, ROAD_HIGHWAY[3] = {0.2f, 0.2f, 0.22f}, ROAD_DIRT[3] = {0.45f, 0.36f, 0.25f};
}  // namespace

Mesh road_mesh_from(const RoadShape& r, const TerrainConfig& ground, int texture) {
    const float* tone = r.kind == "highway" ? ROAD_HIGHWAY : r.kind == "dirt" ? ROAD_DIRT : ROAD_STREET;
    constexpr int ACROSS = 5;
    Mesh m;
    const size_t n = r.x.size();
    double along = 0;
    const bool loop = r.closed && n > 2;  // the last sample is the first: the seam looks both ways
    for (size_t k = 0; k < n; k++) {
        const size_t a = k ? k - 1 : loop ? n - 2 : 0, b = k + 1 < n ? k + 1 : loop ? 1 : n - 1;
        double fx = r.x[b] - r.x[a], fz = r.z[b] - r.z[a];
        const double len = std::sqrt(fx * fx + fz * fz), rise = (r.y[b] - r.y[a]) / std::max(len, 1e-6);
        fx /= std::max(len, 1e-6), fz /= std::max(len, 1e-6);
        if (k) along += std::hypot(r.x[k] - r.x[k - 1], r.z[k] - r.z[k - 1]);
        const float ny = float(1 / std::sqrt(1 + rise * rise)), nx = float(-rise * fx) * ny, nz = float(-rise * fz) * ny;
        for (int c = 0; c < ACROSS; c++) {  // from the left edge to the right one
            const double side = -1 + 2.0 * c / (ACROSS - 1), x = r.x[k] - fz * r.half * side, z = r.z[k] + fx * r.half * side;
            Vertex v{{float(x), float(terrain_height(ground, x, z) + 0.05), float(z)}, {nx, ny, nz}};
            for (int i = 0; i < 3; i++) v.color[i] = texture >= 0 ? 1 : tone[i];
            v.uv[0] = float(r.half * side / ASPHALT_METERS + 0.5), v.uv[1] = float(along / ASPHALT_METERS);
            m.vertices.push_back(v);
        }
    }
    m.texture = texture;
    for (uint32_t k = 0; k + 1 < uint32_t(n); k++)
        for (uint32_t c = 0; c + 1 < ACROSS; c++) {
            const uint32_t a = k * ACROSS + c, b = a + 1, d = a + ACROSS, e = d + 1;  // facing up, like the chunks
            m.indices.insert(m.indices.end(), {a, b, d, d, b, e});
        }
    drape(m, ground, 0.05);
    return m;
}

Mesh junction_mesh_from(const RoadJunction& j, const TerrainConfig& ground, int texture) {
    const float* tone = j.kind == "highway" ? ROAD_HIGHWAY : j.kind == "dirt" ? ROAD_DIRT : ROAD_STREET;
    Mesh m;
    auto vertex = [&](double x, double z) {
        Vertex v{{float(x), float(terrain_height(ground, x, z) + 0.09), float(z)}, {0, 1, 0}};  // over the strips
        for (int c = 0; c < 3; c++) v.color[c] = texture >= 0 ? 1 : tone[c];
        v.uv[0] = float(x / ASPHALT_METERS), v.uv[1] = float(z / ASPHALT_METERS);  // the world's grid
        m.vertices.push_back(v);
    };
    m.texture = texture;
    vertex(j.x, j.z);
    for (size_t i = 0; i + 1 < j.outline.size(); i += 2) vertex(j.outline[i], j.outline[i + 1]);
    const uint32_t count = uint32_t(m.vertices.size()) - 1;
    for (uint32_t i = 0; i < count; i++) m.indices.insert(m.indices.end(), {0, 1 + (i + 1) % count, 1 + i});
    drape(m, ground, 0.09);
    return m;
}

// The sidewalks: their triangles as they are, each with its own facing (lit as flat faces), concrete grey.
// Tops: the texture on the world's grid. Curbs' faces: along the face, the image's lower half standing.
Mesh walk_mesh_from(const RoadNetwork& n, bool tops, int texture) {
    static const float CONCRETE[3] = {0.6f, 0.6f, 0.57f};
    Mesh m;
    m.texture = texture;
    for (size_t t = 0; t + 9 <= n.walk.size(); t += 9) {
        const float* p = &n.walk[t];
        const float ux = p[3] - p[0], uy = p[4] - p[1], uz = p[5] - p[2], vx = p[6] - p[0], vy = p[7] - p[1], vz = p[8] - p[2];
        float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
        const float len = std::sqrt(nx * nx + ny * ny + nz * nz);
        if (len < 1e-9f) continue;
        nx /= len, ny /= len, nz /= len;
        if (ny < -0.01f) nx = -nx, ny = -ny, nz = -nz;  // tops face up
        if ((ny > 0.7f) != tops) continue;
        const float low = std::min({p[1], p[4], p[7]}), side = std::hypot(nx, nz);
        const float tx = side > 1e-6f ? -nz / side : 1, tz = side > 1e-6f ? nx / side : 0;  // along the face
        for (int c = 0; c < 3; c++) {
            Vertex v{{p[c * 3], p[c * 3 + 1] + 0.05f, p[c * 3 + 2]}, {nx, ny, nz}};  // as high over the ground as the road strips
            for (int i = 0; i < 3; i++) v.color[i] = texture >= 0 ? 1 : CONCRETE[i];
            if (tops) v.uv[0] = float(p[c * 3] / WALK_METERS), v.uv[1] = float(p[c * 3 + 2] / WALK_METERS);
            else v.uv[0] = float((p[c * 3] * tx + p[c * 3 + 2] * tz) / CURB_METERS), v.uv[1] = float(std::max(0.5, 1 - (p[c * 3 + 1] - low) / CURB_HEIGHT));  // a taller face: still the face
            m.indices.push_back(uint32_t(m.vertices.size())), m.vertices.push_back(v);
        }
    }
    return m;
}

std::map<std::pair<int, int>, Mesh> split_by_chunk(const Mesh& whole, double chunk) {
    std::map<std::pair<int, int>, Mesh> pieces;
    for (size_t t = 0; t + 2 < whole.indices.size(); t += 3) {
        const Vertex* v[3] = {&whole.vertices[whole.indices[t]], &whole.vertices[whole.indices[t + 1]], &whole.vertices[whole.indices[t + 2]]};
        const double x = (v[0]->pos[0] + v[1]->pos[0] + v[2]->pos[0]) / 3, z = (v[0]->pos[2] + v[1]->pos[2] + v[2]->pos[2]) / 3;
        Mesh& p = pieces[{int(std::floor(x / chunk)), int(std::floor(z / chunk))}];
        p.texture = whole.texture;
        for (const Vertex* each : v) p.indices.push_back(uint32_t(p.vertices.size())), p.vertices.push_back(*each);
    }
    return pieces;
}
