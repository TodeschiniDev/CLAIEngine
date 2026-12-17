// renew @Building: a building already on the map becomes the ready-made one of the level as it is now (building{}),
// same place and direction. Where that is: kept in three of its pieces (Placement::spot); in older maps, from the pieces
// that did not change between the two; else the middle of what is there.
#include "edits.h"
#include "edits_text.h"
#include <algorithm>
#include <map>
#include <tuple>

namespace {

struct Spot {
    double x = 0, y = 0, z = 0, yaw = 0;
    int votes = 0;  // how many pieces agree
};

double turn(double degrees) { return std::fmod(std::fmod(degrees, 360) + 360, 360); }

bool same_kind(const Placement& a, const Placement& b) {
    return a.archetype == b.archetype && std::equal(a.box, a.box + 3, b.box, [](double p, double q) { return std::fabs(p - q) < 0.005; });
}

bool same_place(const Placement& a, const Placement& b) {
    const double turned = turn(a.yaw - b.yaw);
    return std::fabs(a.x - b.x) < 0.02 && std::fabs(a.y - b.y) < 0.02 && std::fabs(a.z - b.z) < 0.02 && std::min(turned, 360 - turned) < 0.5;
}

bool read_spot(const Placement& p, Placement& q, std::string& name) {
    std::istringstream in(p.spot);
    return bool(in >> q.x >> q.y >> q.z >> q.yaw) && bool(std::getline(in >> std::ws, name));
}

// The middle and the foot of these pieces, turned by yaw.
Spot middle_of(const std::vector<Placement>& pieces, double yaw) {
    double x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9, y0 = 1e9;
    for (const Placement& p : pieces) {
        double x = p.x, z = p.z;
        turn_about(yaw, 0, 0, x, z);
        const double a = (p.yaw + yaw) * 3.14159265358979323846 / 180, c = std::fabs(std::cos(a)), s = std::fabs(std::sin(a));
        const double hx = c * p.box[0] + s * p.box[2], hz = s * p.box[0] + c * p.box[2];
        x0 = std::min(x0, x - hx), x1 = std::max(x1, x + hx), z0 = std::min(z0, z - hz), z1 = std::max(z1, z + hz), y0 = std::min(y0, p.y);
    }
    return {(x0 + x1) / 2, y0, (z0 + z1) / 2, yaw, 1};
}

// Nothing in common: the same middle and foot, turned as the biggest floor is.
Spot guess(const std::vector<const Placement*>& there, const std::vector<Placement>& ready) {
    std::vector<Placement> old;
    for (const Placement* p : there) old.push_back(*p);
    auto floor = [](const std::vector<Placement>& all) {
        return *std::max_element(all.begin(), all.end(), [](const Placement& a, const Placement& b) { return a.box[0] * a.box[2] < b.box[0] * b.box[2]; });
    };
    const double yaw = turn(floor(old).yaw - floor(ready).yaw);
    const Spot from = middle_of(ready, yaw), to = middle_of(old, 0);
    return {to.x - from.x, to.y - from.y, to.z - from.z, yaw, 1};
}

// Where the ready-made building was placed, if these pieces came from it: each pair of equal pieces votes for one spot,
// and a piece that keeps the spot counts more than all of them.
Spot spot_of(const std::vector<const Placement*>& there, const std::vector<Placement>& ready) {
    std::map<std::tuple<long, long, long, long>, Spot> spots;
    Spot best;
    for (const Placement* p : there) {
        auto vote = [&](const Placement& q, int weight) {
            Spot s;
            double x = q.x, z = q.z;
            s.yaw = turn(p->yaw - q.yaw), turn_about(s.yaw, 0, 0, x, z);
            s.x = p->x - x, s.y = p->y - q.y, s.z = p->z - z;
            Spot& kept = spots.emplace(std::tuple{std::lround(s.x * 10), std::lround(s.y * 10), std::lround(s.z * 10), std::lround(s.yaw) % 360}, Spot{s.x, s.y, s.z, s.yaw, 0}).first->second;
            if ((kept.votes += weight) > best.votes) best = kept;
        };
        Placement q;
        std::string name;
        if (read_spot(*p, q, name)) vote(q, 100000);
        for (const Placement& r : ready)
            if (same_kind(*p, r)) vote(r, 1);
    }
    return best;
}

}  // namespace

// The ready-made building a group came from: by its name ("Comando 2"), else (renamed) the one most alike. "" = none.
std::string Edits::ready_made(const std::string& group) const {
    for (const Placement& p : doc.placed) {
        Placement q;
        std::string name;
        if (!group.empty() && p.group == group && read_spot(p, q, name) && buildings.count(name)) return name;
    }
    if (buildings.count(group)) return group;
    if (const std::string stem = group.substr(0, group.find_last_not_of("0123456789 ") + 1); buildings.count(stem)) return stem;
    std::vector<const Placement*> there;
    for (const Placement& p : doc.placed)
        if (!group.empty() && p.group == group) there.push_back(&p);
    std::string found;
    double alike = 0.5;  // at least half of it
    for (const auto& [name, ready] : buildings)
        if (const double part = double(spot_of(there, ready).votes) / double(ready.size()); part > alike) alike = part, found = name;
    return found;
}

EditResult Edits::renew_command(std::istringstream& in) {
    EditResult r;
    std::string word, group;
    in >> word;
    for (const std::string& g : groups())
        if (set_text(pieces_of(g)) == word) group = g;
    if (group.empty()) return fail("renew @Predio. Nao ha predio '" + word + "'");
    const std::string name = ready_made(group);
    if (name.empty()) return fail(group + " não veio da lista de prédios prontos");
    std::vector<const Placement*> there;
    for (const Placement& p : doc.placed)
        if (p.group == group) there.push_back(&p);
    const std::vector<Placement>& ready = buildings.at(name);
    Spot at = spot_of(there, ready);
    const bool guessed = at.votes < 3 && at.votes < int(ready.size());  // one or two alike: chance
    if (guessed) at = guess(there, ready);
    std::vector<std::string> kept;
    std::vector<Placement> fresh;
    std::map<std::string, std::string> spots;  // of the kept ones
    for (size_t i = 0; i < ready.size(); i++) {  // a piece that did not change stays, with its name and its paint
        Placement q = ready[i];
        q.spot = spot_text(name, q, i, ready.size());
        turn_about(at.yaw, 0, 0, q.x, q.z);
        q.x += at.x, q.y += at.y, q.z += at.z, q.yaw = turn(q.yaw + at.yaw), q.group = group;
        auto old = std::find_if(there.begin(), there.end(), [&](const Placement* p) {
            return same_kind(*p, q) && same_place(*p, q) && std::find(kept.begin(), kept.end(), p->name) == kept.end();
        });
        if (old == there.end()) fresh.push_back(q);
        else kept.push_back((*old)->name), spots[kept.back()] = q.spot;
    }
    r.set = kept;
    const size_t gone = there.size() - kept.size();
    if (fresh.empty() && gone == 0) return r.message = group + " já está na versão mais nova", r;
    for (const auto& [piece, spot] : spots) find_mut(piece)->spot = spot;
    std::erase_if(doc.placed, [&](const Placement& p) { return p.group == group && std::find(kept.begin(), kept.end(), p.name) == kept.end(); });
    for (Placement& q : fresh) q.name = next_name(), r.set.push_back(q.name), doc.placed.push_back(q);
    r.objects = true;
    r.message = group + " atualizado: " + std::to_string(fresh.size()) + " peças novas, " + std::to_string(gone) + " tiradas" + (guessed ? ". Confira a direção dele (Q / E gira)" : "");
    return r;
}
