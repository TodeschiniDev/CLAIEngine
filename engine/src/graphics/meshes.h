#pragma once
#include <cmath>
#include <cstdint>
#include <vector>

struct Vertex {
    float pos[3];
    float normal[3];
    float color[3] = {1, 1, 1};  // multiplied by the object color (white = the object color as is)
    float uv[2] = {0, 0};        // where in the mesh's texture (0 to 1, rows from the top)
};

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    int texture = -1;  // from Video::upload_texture, multiplied by the colors (-1 = none: white)
    int normal_map = -1;  // relief (_N: OpenGL, green up), from Video::upload_texture (-1 = flat, as before)
    int rough_map = -1;   // shine (_R: red 0 = smooth, 1 = rough), from Video::upload_texture (-1 = no shine)
    float tile[2] = {0, 0};  // m: the textures laid by the place in the world, one repetition this big (0 = by uv)
};

// Vertex of a skinned mesh (animated character): follows up to 4 bones (index into the skin, weight).
struct SkinnedVertex {
    float pos[3];
    float normal[3];
    float uv[2];
    uint16_t joints[4];
    float weights[4];
};

// Cube of half edge 1 (-1 to 1), one normal per face.
inline Mesh cube() {
    Mesh m;
    const float n[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (auto& f : n) {
        int axis = f[0] ? 0 : f[1] ? 1 : 2, a = (axis + 1) % 3, b = (axis + 2) % 3;
        uint32_t base = uint32_t(m.vertices.size());
        const float corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
        for (auto& c : corners) {
            Vertex v{};
            v.pos[axis] = f[axis], v.pos[a] = c[0], v.pos[b] = c[1];
            v.normal[0] = f[0], v.normal[1] = f[1], v.normal[2] = f[2];
            m.vertices.push_back(v);
        }
        for (uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u}) m.indices.push_back(base + i);
    }
    return m;
}

// Sphere of radius 1, in bands (latitude) and segments (longitude).
inline Mesh sphere(int strips = 12, int segments = 18) {
    Mesh m;
    const float pi = 3.14159265f;
    for (int i = 0; i <= strips; i++) {
        float lat = pi * i / strips;
        for (int k = 0; k <= segments; k++) {
            float lon = 2 * pi * k / segments;
            Vertex v;
            v.normal[0] = std::sin(lat) * std::cos(lon), v.normal[1] = std::cos(lat), v.normal[2] = std::sin(lat) * std::sin(lon);
            for (int c = 0; c < 3; c++) v.pos[c] = v.normal[c];
            m.vertices.push_back(v);
        }
    }
    for (int i = 0; i < strips; i++)
        for (int k = 0; k < segments; k++) {
            uint32_t a = uint32_t(i * (segments + 1) + k), b = a + uint32_t(segments + 1);
            for (uint32_t x : {a, b, a + 1, a + 1, b, b + 1}) m.indices.push_back(x);
        }
    return m;
}

// Capsule standing on Y: total height 2 (from -1 to 1), radius 1/3 (proportions of a 1.8 m person, 0.3 wide).
inline Mesh capsule(int strips = 12, int segments = 18) {
    Mesh m = sphere(strips, segments);
    const float r = 1.0f / 3, reach = 1 - r;  // the half spheres sit at +-reach
    for (Vertex& v : m.vertices) {
        for (int c = 0; c < 3; c++) v.pos[c] = v.normal[c] * r;
        v.pos[1] += v.normal[1] >= 0 ? reach : -reach;
    }
    return m;
}
