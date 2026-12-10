#include "terrain_draw.h"
#include <algorithm>
#include <cmath>

namespace {
const float SAND[3] = {0.76f, 0.7f, 0.5f}, ROCK[3] = {0.45f, 0.43f, 0.4f};
}  // namespace

Mesh chunk_mesh_from(const TerrainConfig& c, int cx, int cz) {
    const std::vector<float> h = chunk_heights(c, cx, cz);
    const int n = c.samples;
    const float step = float(c.chunk / (n - 1));
    auto at = [&](int i, int j) { return h[size_t(std::clamp(j, 0, n - 1)) * size_t(n) + size_t(std::clamp(i, 0, n - 1))]; };
    Mesh m;
    m.vertices.reserve(size_t(n) * size_t(n));
    for (int j = 0; j < n; j++)
        for (int i = 0; i < n; i++) {
            // Normal from the neighbors (inside the chunk; the edge uses its own row).
            float dx = (at(i + 1, j) - at(i - 1, j)) / (2 * step), dz = (at(i, j + 1) - at(i, j - 1)) / (2 * step);
            float len = std::sqrt(dx * dx + 1 + dz * dz);
            Vertex v{{i * step, at(i, j), j * step}, {-dx / len, 1 / len, -dz / len}};
            const float hgt = at(i, j), up = 1 / len;  // up: 1 = flat, smaller = steeper
            const float* tone = hgt < 2.6f ? SAND : up < 0.78f ? ROCK : c.color;
            for (int k = 0; k < 3; k++) v.color[k] = tone[k];
            m.vertices.push_back(v);
        }
    for (int j = 0; j + 1 < n; j++)
        for (int i = 0; i + 1 < n; i++) {
            uint32_t a = uint32_t(j * n + i), b = a + 1, d = a + uint32_t(n), e = d + 1;
            m.indices.insert(m.indices.end(), {a, d, b, b, d, e});
        }
    return m;
}

// The strip follows the ground as the terrain has it (5 lines across), so no ground ever shows through it.
namespace {
Mesh flat_sheet(float half) {
    Mesh m;
    m.vertices = {{{-half, 0, -half}, {0, 1, 0}}, {{half, 0, -half}, {0, 1, 0}}, {{-half, 0, half}, {0, 1, 0}}, {{half, 0, half}, {0, 1, 0}}};
    m.indices = {0, 2, 1, 1, 2, 3};
    return m;
}
}  // namespace

void TerrainMeshes::upload_road(Video& video, const Mesh& whole, double chunk, int relief) {
    for (auto& [where, piece] : split_by_chunk(whole, chunk)) piece.normal_map = relief, road_mesh.push_back({where, video.upload(piece)});
}

int TerrainMeshes::sync(Video& video, const World& m, bool wait) {
    if (!m.terrain.enabled) return 0;
    if (sea < 0) sea = video.upload(flat_sheet(float(m.terrain.size) * 2)), built_for = m.terrain;
    if (const uint64_t v = m.terrain.roads ? m.terrain.roads->version : 0; v != roads_built) {  // the roads changed
        for (const auto& [chunk, mesh] : road_mesh) video.release_mesh(mesh);
        road_mesh.clear();
        if (!look_loaded) look = load_road_look(video, roads_folder), notes += look.notes, look_loaded = true;
        auto surface = [&](const std::string& kind) { return kind == "dirt" ? look.dirt : look.asphalt; };
        auto relief = [&](int texture) {  // the relief map that goes with a surface
            return texture < 0 ? -1 : texture == look.dirt ? look.dirt_n : texture == look.asphalt ? look.asphalt_n
                                  : texture == look.walk ? look.walk_n : look.curb_n;
        };
        if (m.terrain.roads)
            for (const RoadShape& r : m.terrain.roads->roads)
                if (r.x.size() >= 2) upload_road(video, road_mesh_from(r, m.terrain, surface(r.kind)), m.terrain.chunk, relief(surface(r.kind)));
        if (m.terrain.roads)
            for (const RoadJunction& j : m.terrain.roads->junctions)
                if (j.outline.size() >= 6) upload_road(video, junction_mesh_from(j, m.terrain, surface(j.kind)), m.terrain.chunk, relief(surface(j.kind)));
        if (m.terrain.roads && !m.terrain.roads->walk.empty())
            for (const bool tops : {true, false})
                upload_road(video, walk_mesh_from(*m.terrain.roads, tops, tops ? look.walk : look.curb), m.terrain.chunk, relief(tops ? look.walk : look.curb));
        roads_built = v;
    }
    constexpr int UPLOADS_PER_FRAME = 4;
    std::map<std::pair<int, int>, int> next;
    int uploaded = 0;
    std::vector<std::pair<int, int>> keys;  // the chunks to draw: the game's, and in the editor those around the view
    for (const LoadedChunk& c : m.state.chunks) keys.push_back({c.cx, c.cz});
    if (around)
        for (const auto& k : wanted_chunks(m.terrain, around_x, around_z))
            if (std::find(keys.begin(), keys.end(), k) == keys.end()) keys.push_back(k);
    for (const auto& key : keys) {
        const LoadedChunk c{key.first, key.second};
        const uint64_t now = layer_stamp(m.terrain.layer.get(), c.cx, c.cz) ^ road_stamp(m.terrain.roads.get(), c.cx, c.cz, m.terrain.chunk) << 32;
        if (auto it = chunk_mesh.find(key); it != chunk_mesh.end()) {
            if (stamp[key] != now) {  // sculpted: made again right now (the brush must be seen while it paints)
                video.release_mesh(it->second);
                it->second = video.upload(chunk_mesh_from(m.terrain, c.cx, c.cz)), uploaded++;
                stamp[key] = now;
                plans.erase(key);  // the trees follow the sculpted ground
            }
            next[key] = it->second, chunk_mesh.erase(it);
            continue;
        }
        if (wait) {
            stamp[key] = now;
            next[key] = video.upload(chunk_mesh_from(m.terrain, c.cx, c.cz)), uploaded++;
            continue;
        }
        auto b = building.find(key);
        if (b == building.end()) {  // new chunk: build its mesh in another thread (the rules are pure functions)
            stamp[key] = now;  // what it is built from (sculpted meanwhile: made again when it shows up)
            building[key] = std::async(std::launch::async, chunk_mesh_from, m.terrain, c.cx, c.cz);
            continue;
        }
        if (uploaded < UPLOADS_PER_FRAME && b->second.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            next[key] = video.upload(b->second.get()), uploaded++;
            building.erase(b);
        }
    }
    for (const auto& [key, mesh] : chunk_mesh) video.release_mesh(mesh), plans.erase(key);  // chunks that went away
    chunk_mesh.swap(next);
    for (const auto& [key, mesh] : chunk_mesh)
        if (!plans.count(key)) plans[key] = chunk_props(m.terrain, key.first, key.second);
    for (auto b = building.begin(); b != building.end();)  // gone before its mesh was ready: drop it
        b = std::find(keys.begin(), keys.end(), b->first) != keys.end() ? std::next(b) : building.erase(b);
    return uploaded;
}

void TerrainMeshes::add_to_scene(const World& m, const SceneMeshes& meshes, std::vector<DrawItem>& scene,
                                 const std::vector<int>& tree_model, const std::vector<int>& rock_model) const {
    if (!m.terrain.enabled) return;
    const float none[4] = {0, 0, 0, 1};
    if (sea >= 0) {
        DrawItem d;
        d.mesh = sea;
        const float at[3] = {0, 0, 0};
        d.model = Mat4::object(at, none, 1);
        d.color[0] = 0.12f, d.color[1] = 0.25f, d.color[2] = 0.38f;
        scene.push_back(d);
    }
    for (const auto& [chunk, mesh] : road_mesh) {
        if (!chunk_mesh.count(chunk)) continue;  // its ground is not on screen
        DrawItem d;
        d.mesh = mesh;
        const float at[3] = {0, 0, 0};
        d.model = Mat4::object(at, none, 1);
        d.color[0] = d.color[1] = d.color[2] = 1;  // the color comes from the vertices (kind of road)
        scene.push_back(d);
    }
    for (const auto& [key, mesh] : chunk_mesh) {
        {
            DrawItem d;
            d.mesh = mesh;
            const float at[3] = {float(key.first * m.terrain.chunk), 0, float(key.second * m.terrain.chunk)};
            d.model = Mat4::object(at, none, 1);
            d.color[0] = d.color[1] = d.color[2] = 1;  // the colors come from the vertices (sand, grass, rock)
            scene.push_back(d);
        }
        const auto plan = plans.find(key);
        if (plan == plans.end()) continue;
        for (const PropPlan& p : plan->second) {  // where its still body is (world.cpp), the same rules
            const Vector3 b{p.x, p.kind == 0 ? p.y + TREE_TRUNK * 1.6 * p.size : p.y + p.size * 0.3, p.z};
            DrawItem d;
            if (const std::vector<int>& model = p.kind == 0 ? tree_model : rock_model; !model.empty()) {  // final art: pivot on the ground
                auto a = m.archetypes.find(p.kind == 0 ? "tree" : "rock");
                const double half = p.kind == 0 ? TREE_TRUNK * 1.6 * p.size : p.size * 0.3;
                const float base[3] = {float(b.x), float(b.y - half), float(b.z)};
                d.model = Mat4::object(base, none, float(p.size * a->second.scale));
                for (int part : model) d.mesh = part, scene.push_back(d);
                continue;
            }
            if (p.kind == 0) {  // tree: trunk block and a round crown above it
                const float half = float(TREE_TRUNK * 1.6 * p.size), base[3] = {float(b.x), float(b.y), float(b.z)};
                d.mesh = meshes.cube, d.model = Mat4::object(base, none, half);
                d.color[0] = 0.33f, d.color[1] = 0.22f, d.color[2] = 0.12f;
                scene.push_back(d);
                const float crown[3] = {float(b.x), float(b.y + half + TREE_CROWN * p.size * 0.8), float(b.z)};
                d.mesh = meshes.sphere, d.model = Mat4::object(crown, none, float(TREE_CROWN * p.size));
                d.color[0] = 0.18f, d.color[1] = 0.38f, d.color[2] = 0.16f;
                scene.push_back(d);
            } else {
                const float at[3] = {float(b.x), float(b.y), float(b.z)};
                d.mesh = meshes.sphere, d.model = Mat4::object(at, none, float(p.size));
                d.color[0] = d.color[1] = d.color[2] = 0.45f;
                scene.push_back(d);
            }
        }
    }
}

void TerrainMeshes::reset(Video& video, const TerrainConfig& next) {
    const TerrainConfig& a = built_for;
    const bool same = a.enabled == next.enabled && a.seed == next.seed && a.size == next.size && a.chunk == next.chunk &&
                      a.samples == next.samples && a.height == next.height && a.flat_radius == next.flat_radius &&
                      a.flat_blend == next.flat_blend && (a.flat_height == next.flat_height || (a.flat_height != a.flat_height && next.flat_height != next.flat_height)) &&
                      a.color[0] == next.color[0] &&
                      a.color[1] == next.color[1] && a.color[2] == next.color[2];
    built_for = next;
    if (same) return;
    building.clear();  // waits for the threads still building
    for (const auto& [key, mesh] : chunk_mesh) video.release_mesh(mesh);
    chunk_mesh.clear(), plans.clear();
    stamp.clear();
    for (const auto& [chunk, mesh] : road_mesh) video.release_mesh(mesh);
    road_mesh.clear(), roads_built = 0;
    if (sea >= 0) video.release_mesh(sea);
    sea = -1;
}
