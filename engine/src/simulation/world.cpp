#include "world.h"
#include <stdexcept>

Snapshot snapshot(const World& m) { return {m.state, m.physics.save()}; }

// Recria a fisica exatamente com os corpos da foto (objetos criados depois somem, destruidos voltam),
// sempre do mesmo jeito: quem restaurar a mesma foto fica com a mesma fisica.
void restore(World& m, const Snapshot& f) {
    m.state = f.state;
    m.to_create.clear();
    m.to_destroy.clear();
    m.physics.clear_all();
    for (const Object& o : m.state.objects)
        m.physics.create(o.shape, o.half_height, o.origin, o.movable, o.body);
    if (!m.physics.restore(f.physics)) throw std::runtime_error("fisica nao aceitou a foto");
}

void add_object(World& m, Object o) {
    State& e = m.state;
    if (find_object(m, o.name)) throw std::runtime_error("ja existe um objeto chamado '" + o.name + "'");
    uint32_t index;
    if (!e.free_bodies.empty()) index = e.free_bodies.back(), e.free_bodies.pop_back();
    else if (e.next_body < PhysicsWorld::MAX_BODIES) index = e.next_body++;
    else throw std::runtime_error("limite de " + std::to_string(PhysicsWorld::MAX_BODIES) + " objetos");
    o.body = m.physics.create(o.shape, o.half_height, o.origin, o.movable, index);
    e.objects.push_back(o);
}

void apply_requests(World& m) {
    for (const std::string& name : m.to_destroy) {
        auto& list = m.state.objects;
        for (size_t i = 0; i < list.size(); i++)
            if (list[i].name == name) {
                m.physics.remove_body(list[i].body);
                m.state.free_bodies.push_back(list[i].body & 0x7FFFFF);  // indice sem o numero de sequencia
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

void build_navigation(World& m) {
    if (!m.nav_config.enabled) return;
    std::vector<StaticBox> boxes;
    for (const Object& o : m.state.objects)
        if (!o.movable) boxes.push_back({o.origin, o.half_height});
    std::string error = m.navigation.build(boxes, m.nav_config);
    if (!error.empty()) throw std::runtime_error("navigation{}: " + error);
    m.events.add(0, "mapa de caminhos: " + std::to_string(m.navigation.polygons()) + " poligonos");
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
                        {"quit", "Sair"}, {"play_again", "Jogar de novo"}};
    by_language["en"] = {{"paused", "Paused"}, {"resume", "Continue"}, {"restart", "Restart"},
                        {"quit", "Quit"}, {"play_again", "Play again"}};
}
