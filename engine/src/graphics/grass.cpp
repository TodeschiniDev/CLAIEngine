#include "grass.h"
#include "road.h"
#include "terrain.h"
#include <cmath>

namespace {

constexpr double CELL = 8, REACH = 60;  // m: a cell's side, how far it is drawn
constexpr int TRIES = 90;               // places tried in a cell

float chance(int x, int z, int k) {  // 0 to 1, always the same for the same three numbers
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(z) * 668265263u + uint32_t(k) * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h = (h ^ (h >> 16)) * 2654435769u;
    return float((h ^ (h >> 15)) >> 8) / 16777216.0f;
}

float patches(double x, double z) {  // smooth noise, 0 to 1
    const double fx = std::floor(x), fz = std::floor(z);
    const int ix = int(fx), iz = int(fz);
    float u = float(x - fx), v = float(z - fz);
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    const float a = chance(ix, iz, 7), b = chance(ix + 1, iz, 7), c = chance(ix, iz + 1, 7), d = chance(ix + 1, iz + 1, 7);
    return (a + (b - a) * u) * (1 - v) + (c + (d - c) * u) * v;
}

double amount(const World& w) {  // environment{ grass }: a number, or a tunable's
    const Environment::Knob& k = w.environment.grass;
    const auto it = k.tunable.empty() ? w.tuning.end() : w.tuning.find(k.tunable);
    return it == w.tuning.end() || it->second.text ? k.value : it->second.number;
}

}  // namespace

Mesh grass_tuft(int kind) {
    Mesh m;
    constexpr int BLADES = 16;
    for (int i = 0; i < BLADES; i++) {
        auto r = [&](int k) { return chance(i, kind, 100 + k); };
        const float way = 6.2831853f * r(0), dx = std::cos(way), dz = std::sin(way);
        const float foot = 0.28f * std::sqrt(r(1)), lean = 0.12f + 0.45f * r(2), tall = 0.5f + 0.5f * r(3), wide = 0.016f + 0.014f * r(4);
        const float turn = 6.2831853f * r(5), x = foot * std::cos(turn), z = foot * std::sin(turn), tone = 0.75f + 0.5f * r(6);
        const uint32_t first = uint32_t(m.vertices.size());
        // Foot, middle, tip: bent outward. The normal looks up and out (under 0.7 up: rain on the ground does not count on it).
        const float up[3] = {-0.05f, 0.55f * tall, tall}, out[3] = {0, 0.3f * lean, lean}, half[3] = {wide, wide * 0.75f, 0}, shade[3] = {0.45f, 0.85f, 1.15f};
        for (int k = 0; k < 3; k++)
            for (int s = -1; s <= (k == 2 ? -1 : 1); s += 2) {
                Vertex v;
                v.pos[0] = x + dx * out[k] - dz * half[k] * float(s), v.pos[1] = up[k], v.pos[2] = z + dz * out[k] + dx * half[k] * float(s);
                v.normal[0] = dx * 0.75f, v.normal[1] = 0.66f, v.normal[2] = dz * 0.75f;
                for (float& c : v.color) c = shade[k] * tone;
                m.vertices.push_back(v);
            }
        for (uint32_t t : {0u, 1u, 2u, 1u, 3u, 2u, 2u, 3u, 4u}) m.indices.push_back(first + t);
    }
    return m;
}

std::vector<Grass::Tuft> Grass::grow(const World& w, int cx, int cz, double thick) const {
    std::vector<Tuft> list;
    for (int i = 0; i < TRIES; i++) {
        const double x = (cx + chance(cx, cz, 3 * i)) * CELL, z = (cz + chance(cx, cz, 3 * i + 1)) * CELL;
        const float patch = patches(x * 0.14, z * 0.14) * 0.65f + patches(x * 0.6 + 40, z * 0.6) * 0.35f;  // big patches, broken edges
        const float edge = 0.78f - 0.45f * float(thick), here = (patch - edge) / 0.16f;
        if (here <= 0 || chance(cx, cz, 3 * i + 2) > here) continue;
        const double y = terrain_height(w.terrain, x, z);
        if (y < 0.3 || std::fabs(terrain_height(w.terrain, x + 0.5, z) - y) + std::fabs(terrain_height(w.terrain, x, z + 0.5) - y) > 0.45) continue;
        if (w.terrain.roads && on_road(*w.terrain.roads, x, z)) continue;
        if (w.physics.raycast({x, y + 30, z}, {x, y + 0.12, z}) >= 0) continue;  // a piece over it, or on it
        Tuft t;
        t.at[0] = float(x), t.at[1] = float(y), t.at[2] = float(z);
        t.turn = 6.2831853f * chance(cx, cz, 1000 + i), t.size = 0.22f + 0.3f * chance(cx, cz, 2000 + i) * std::fmin(1.0f, 0.4f + here);
        t.kind = i % KINDS;
        list.push_back(t);
    }
    return list;
}

void Grass::add(Video& video, const World& w, double x, double z, bool wait, std::vector<DrawItem>& scene) {
    const double thick = w.terrain.enabled ? amount(w) : 0;
    if (thick <= 0) return cells.clear();
    for (int k = 0; k < KINDS; k++)
        if (mesh[k] < 0) mesh[k] = video.upload(grass_tuft(k));
    const uint64_t now = uint64_t(uintptr_t(w.terrain.layer.get())) + (w.terrain.roads ? uint64_t(w.terrain.roads->version) << 32 : 0);
    const TerrainConfig& g = w.terrain;
    if (thick != thick_before || now != shape || placed != w.placed || ground.seed != g.seed || ground.flat_radius != g.flat_radius || ground.height != g.height)
        cells.clear(), placed = w.placed, ground = g, shape = now, thick_before = thick;
    const int mx = int(std::floor(x / CELL)), mz = int(std::floor(z / CELL)), reach = int(REACH / CELL) + 1;
    std::erase_if(cells, [&](const auto& c) { return std::abs(c.first.first - mx) > reach + 2 || std::abs(c.first.second - mz) > reach + 2; });
    int fresh = wait ? 1 << 20 : 12;  // cells made in a frame
    for (int cz = mz - reach; cz <= mz + reach; cz++)
        for (int cx = mx - reach; cx <= mx + reach; cx++) {
            auto it = cells.find({cx, cz});
            if (it == cells.end()) {
                if (fresh-- <= 0) continue;
                it = cells.emplace(std::pair{cx, cz}, grow(w, cx, cz, thick)).first;
            }
            for (const Tuft& t : it->second) {
                const float far = float(std::hypot(t.at[0] - x, t.at[2] - z) / REACH);
                if (far >= 1) continue;
                const float small = far < 0.75f ? 1 : (1 - far) * 4;  // sinks at the edge: no line where it ends
                const float q[4] = {0, std::sin(t.turn / 2), 0, std::cos(t.turn / 2)};
                DrawItem d;
                d.mesh = mesh[t.kind], d.model = Mat4::object(t.at, q, t.size * small), d.shadow = false;
                d.color[0] = 0.62f, d.color[1] = 0.58f, d.color[2] = 0.26f;
                scene.push_back(d);
            }
        }
}

size_t Grass::tufts() const {
    size_t n = 0;
    for (const auto& [at, list] : cells) n += list.size();
    return n;
}
