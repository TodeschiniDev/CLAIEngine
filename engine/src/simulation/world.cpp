#include "gates.h"
#include "stairs.h"
#include "world.h"
#include "collision_mesh.h"
#include "road_walk.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

Snapshot snapshot(const World& m) { return {m.state, m.physics.save()}; }

namespace {

uint32_t new_body_index(State& e) {
    if (!e.free_bodies.empty()) {
        uint32_t i = e.free_bodies.back();
        e.free_bodies.pop_back();
        return i;
    }
    if (e.next_body < PhysicsWorld::MAX_BODIES) return e.next_body++;
    throw std::runtime_error("limite de " + std::to_string(PhysicsWorld::MAX_BODIES) + " corpos");
}

void free_body(World& m, uint32_t body) {
    if (body < m.glass_body.size()) m.glass_body[body] = 0;  // its number may go to a piece of ground
    m.physics.remove_body(body);
    m.state.free_bodies.push_back(body & 0x7FFFFF);  // index without the sequence number
}

// Physics of one chunk: the ground and its props. With 'reuse', uses the bodies already in 'c' (restore).
void create_chunk_bodies(World& m, LoadedChunk& c, bool reuse) {
    const TerrainConfig& t = m.terrain;
    const std::vector<float> h = chunk_heights(t, c.cx, c.cz);
    const uint32_t ground = reuse ? c.body : new_body_index(m.state);
    c.body = m.physics.create_heightfield(c.cx * t.chunk, c.cz * t.chunk, t.samples, t.chunk / (t.samples - 1), h.data(), ground);
    const std::vector<float> walk = t.roads ? walk_in(*t.roads, c.cx * t.chunk, c.cz * t.chunk, t.chunk) : std::vector<float>{};
    if (!reuse) c.walk = LoadedChunk::NONE;
    if (!walk.empty()) {  // the sidewalks: a still mesh of their triangles (world coordinates)
        std::vector<uint32_t> corners(walk.size() / 3);
        for (uint32_t i = 0; i < corners.size(); i++) corners[i] = i;
        const uint32_t index = reuse && c.walk != LoadedChunk::NONE ? c.walk : new_body_index(m.state);
        c.walk = m.physics.create_mesh(walk, corners, 1, {0, 0, 0}, 0, index);
    }
    const std::vector<PropPlan> plan = chunk_props(t, c.cx, c.cz);
    if (!reuse) c.props.clear();
    for (size_t i = 0; i < plan.size(); i++) {
        const PropPlan& p = plan[i];
        const uint32_t index = reuse ? c.props[i].body : new_body_index(m.state);
        // Tree: a block at the foot (the trunk); rock: a ball half buried.
        const double half = p.kind == 0 ? TREE_TRUNK * 1.6 * p.size : p.size;
        const Vector3 at{p.x, p.kind == 0 ? p.y + half : p.y + p.size * 0.3, p.z};
        const uint32_t body = m.physics.create(p.kind == 0 ? ShapeKind::box : ShapeKind::sphere, half, at, false, index);
        if (reuse) c.props[i].body = body;
        else c.props.push_back({body, p.kind, p.size});
    }
}

Vector3 focus_position(World& m) {
    if (Object* o = find_object(m, m.terrain.focus)) return m.physics.position(o->body);
    return {0, 0, 0};
}

}  // namespace

void refresh_chunks(World& m, const std::vector<std::pair<int, int>>& chunks) {
    for (LoadedChunk& c : m.state.chunks) {
        if (std::find(chunks.begin(), chunks.end(), std::make_pair(c.cx, c.cz)) == chunks.end()) continue;
        for (const Prop& p : c.props) free_body(m, p.body);
        if (c.walk != LoadedChunk::NONE) free_body(m, c.walk);
        free_body(m, c.body);
        create_chunk_bodies(m, c, false);
    }
}

void update_terrain(World& m, bool all_now) {
    if (!m.terrain.enabled) return;
    const Vector3 f = focus_position(m);
    const auto wanted = wanted_chunks(m.terrain, f.x, f.z);
    auto& list = m.state.chunks;
    // Unload what is no longer wanted (in load order), then load the nearest missing ones.
    for (size_t i = 0; i < list.size();) {
        bool keep = false;
        for (const auto& [cx, cz] : wanted) keep = keep || (cx == list[i].cx && cz == list[i].cz);
        if (keep) {
            i++;
            continue;
        }
        for (const Prop& p : list[i].props) free_body(m, p.body);
        if (list[i].walk != LoadedChunk::NONE) free_body(m, list[i].walk);
        free_body(m, list[i].body);
        list.erase(list.begin() + long(i));
    }
    int budget = all_now || m.terrain.loads_per_step <= 0 ? 1 << 30 : m.terrain.loads_per_step;
    for (const auto& [cx, cz] : wanted) {
        if (budget <= 0) break;
        bool loaded = false;
        for (const LoadedChunk& c : list) loaded = loaded || (c.cx == cx && c.cz == cz);
        if (loaded) continue;
        LoadedChunk c;
        c.cx = cx, c.cz = cz;
        create_chunk_bodies(m, c, false);
        list.push_back(c);
        budget--;
    }
}

// Rebuilds physics with exactly the snapshot's bodies (later-created objects vanish, destroyed ones return),
// sempre do mesmo jeito: quem restaurar a mesma foto fica com a mesma fisica.
void restore(World& m, const Snapshot& f) {
    m.state = f.state;
    m.to_create.clear();
    m.to_destroy.clear();
    m.physics.clear_all();
    for (const Object& o : m.state.objects)
        create_body(m, o, o.body);
    for (LoadedChunk& c : m.state.chunks) create_chunk_bodies(m, c, true);
    if (!m.physics.restore(f.physics)) throw std::runtime_error("fisica nao aceitou a foto");
}

namespace {
uint32_t make_body(World& m, const Object& o, uint32_t index) {
    auto c = m.collisions.find(o.archetype);
    auto a = m.archetypes.find(o.archetype);
    if (o.shape == ShapeKind::mesh && c != m.collisions.end() && c->second && a != m.archetypes.end()) {
        // The model's pivot is at the base; the body is at the middle of its box, like the other objects.
        const double scale = a->second.scale;
        if (!c->second->boxes.empty()) {
            std::vector<float> boxes = c->second->boxes;
            for (size_t i = 1; i < boxes.size(); i += 6) boxes[i] -= float(o.half_height / scale);
            return m.physics.create_boxes(boxes, scale, o.origin, o.yaw, index);
        }
        std::vector<float> points = c->second->points;
        for (size_t i = 1; i < points.size(); i += 3) points[i] -= float(o.half_height / scale);
        return m.physics.create_mesh(points, c->second->triangles, scale, o.origin, o.yaw, index);
    }
    if (o.shape == ShapeKind::box && !o.movable && a != m.archetypes.end() && a->second.stairs) {
        std::vector<float> points;
        std::vector<uint32_t> triangles;
        stair_ramp({o.half_x, o.half_height, o.half_z, a->second.stairs_under}, points, triangles);
        return m.physics.create_mesh(points, triangles, 1, o.origin, o.yaw, index);
    }
    const ShapeKind shape = o.shape == ShapeKind::mesh ? ShapeKind::box : o.shape;
    return m.physics.create(shape, o.half_height, o.origin, o.movable, index, o.radius, o.yaw, o.half_x, o.half_z);
}
}  // namespace

uint32_t create_body(World& m, const Object& o, uint32_t index) {
    const uint32_t body = make_body(m, o, index);
    if (body >= m.glass_body.size()) m.glass_body.resize(size_t(body) + 1, 0);
    auto a = m.archetypes.find(o.archetype);
    m.glass_body[body] = a != m.archetypes.end() && (a->second.glass || a->second.rail) ? 1 : 0;
    if (a != m.archetypes.end() && a->second.bush && o.shape == ShapeKind::box && !o.movable) m.physics.make_airy(body), m.glass_body[body] = 2;
    return body;
}

void add_object(World& m, Object o) {
    State& e = m.state;
    if (find_object(m, o.name)) throw std::runtime_error("ja existe um objeto chamado '" + o.name + "'");
    const uint32_t index = new_body_index(e);
    o.body = create_body(m, o, index);
    e.objects.push_back(o);
}

void apply_requests(World& m) {
    for (const std::string& name : m.to_destroy) {
        auto& list = m.state.objects;
        for (size_t i = 0; i < list.size(); i++)
            if (list[i].name == name) {
                free_body(m, list[i].body);
                list.erase(list.begin() + long(i));
                break;
            }
    }
    m.to_destroy.clear();
    std::vector<Object> requests;
    requests.swap(m.to_create);
    for (Object& o : requests) add_object(m, o);
}

uint64_t fingerprint(const World& m) {
    uint64_t h = 1469598103934665603ull;
    auto bytes = [&h](const void* p, size_t n) {
        auto* b = static_cast<const unsigned char*>(p);
        for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 1099511628211ull;
    };
    bytes(&m.state.step, sizeof m.state.step);
    bytes(&m.state.rng.s, sizeof m.state.rng.s);
    bytes(m.state.finish.data(), m.state.finish.size());
    for (const LoadedChunk& c : m.state.chunks) bytes(&c.cx, sizeof c.cx), bytes(&c.cz, sizeof c.cz);
    for (const Object& o : m.state.objects) {
        bytes(o.name.data(), o.name.size());
        for (const auto& [key, v] : o.values) {
            bytes(key.data(), key.size());
            if (v.text) bytes(v.str.data(), v.str.size());
            else bytes(&v.number, sizeof v.number);
        }
    }
    std::string f = m.physics.save();
    bytes(f.data(), f.size());
    return h;
}

Object* find_object(World& m, const std::string& name) {
    for (Object& o : m.state.objects)
        if (o.name == name) return &o;
    return nullptr;
}

constexpr double FIT_MOST = 160;  // m, half side: the biggest a fitted map of paths gets (memory and time to build)

void build_navigation(World& m) {
    if (!m.nav_config.enabled) return;
    std::vector<float> v;
    std::vector<int> t;
    if (!m.steep.max.empty()) m.nav_config.slope = std::min(steepest(m), 89.0) - STEEP_EASE;
    NavConfig cfg = m.nav_config;
    if (cfg.fit > 0) {  // the square asked, grown over all there is (a base made bigger in the editor: 17/12/2026)
        double x0 = cfg.x - cfg.size, x1 = cfg.x + cfg.size, z0 = cfg.z - cfg.size, z1 = cfg.z + cfg.size;
        auto take = [&](double x, double z) {
            x0 = std::min(x0, x - cfg.fit), x1 = std::max(x1, x + cfg.fit), z0 = std::min(z0, z - cfg.fit), z1 = std::max(z1, z + cfg.fit);
        };
        for (const Placement& p : m.placed)  // buildings only: a stray piece far away does not drag the map (test_area has one at -777)
            if (!p.group.empty()) take(p.x, p.z);
        for (const Fence& f : m.fences)
            for (const FencePoint& p : f.points) take(p.x, p.z);
        for (const Patrol& r : m.patrols)
            for (const PatrolPoint& p : r.points) take(p.x, p.z);
        cfg.x = std::round((x0 + x1) / 2), cfg.z = std::round((z0 + z1) / 2);
        cfg.size = std::min(std::ceil(std::max(x1 - x0, z1 - z0) / 2), std::max(cfg.size, FIT_MOST));
    }
    navigation_input(m, cfg, v, t);  // nav_input.cpp
    std::string error = m.navigation.build(v, t, cfg, gate_zones(m));
    if (!error.empty()) throw std::runtime_error("navigation{}: " + error);
    sync_gates(m);
    m.events.add(0, "mapa de caminhos: " + std::to_string(m.navigation.polygons()) + " poligonos, x " + std::to_string(int(cfg.x - cfg.size)) + " a " +
                          std::to_string(int(cfg.x + cfg.size)) + ", z " + std::to_string(int(cfg.z - cfg.size)) + " a " + std::to_string(int(cfg.z + cfg.size)) +
                          ", " + std::to_string(m.navigation.rebuilt()) + " pedacos refeitos");
}

std::string Strings::operator()(const std::string& key) const {
    for (const std::string& i : {language, std::string("pt")}) {
        auto t = by_language.find(i);
        if (t == by_language.end()) continue;
        auto x = t->second.find(key);
        if (x != t->second.end()) return x->second;
    }
    return key;
}

bool Strings::has(const std::string& key) const {
    auto t = by_language.find("pt");
    return t != by_language.end() && t->second.count(key) > 0;
}

Strings::Strings() {
    by_language["pt"] = {{"paused", "Pausado"}, {"resume", "Continuar"}, {"restart", "Recomeçar"},
                        {"quit", "Sair"}, {"play_again", "Jogar de novo"}, {"invade", "Invadir base"}, {"leave_invasion", "Sair da invasão"},
                        {"invade_which", "Qual mapa?"}, {"invade_which_base", "Qual base?"}, {"invade_entry", "Por onde entrar?"}, {"back", "Voltar"}, {"entry", "Entrada"}};
    by_language["en"] = {{"paused", "Paused"}, {"resume", "Continue"}, {"restart", "Restart"},
                        {"quit", "Quit"}, {"play_again", "Play again"}, {"invade", "Invade a base"}, {"leave_invasion", "Leave the invasion"},
                        {"invade_which", "Which map?"}, {"invade_which_base", "Which base?"}, {"invade_entry", "Where to go in?"}, {"back", "Back"}, {"entry", "Entry"}};
}
