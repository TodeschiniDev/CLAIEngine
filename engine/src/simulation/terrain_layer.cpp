#include "terrain_layer.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <sstream>

namespace {

int64_t floor_div(int64_t a, int64_t b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

int16_t cm_of(const TerrainTiles& tiles, int points, int64_t gx, int64_t gz) {
    const int64_t tx = floor_div(gx, points), tz = floor_div(gz, points);
    auto it = tiles.find({int(tx), int(tz)});
    if (it == tiles.end()) return 0;
    return it->second->cm[size_t((gz - tz * points) * points + (gx - tx * points))];
}

int firm_of(const TerrainTiles& tiles, int points, int64_t gx, int64_t gz) {
    const int64_t tx = floor_div(gx, points), tz = floor_div(gz, points);
    auto it = tiles.find({int(tx), int(tz)});
    if (it == tiles.end() || it->second->firm.empty()) return 0;
    return it->second->firm[size_t((gz - tz * points) * points + (gx - tx * points))];
}

bool bare_of(const TerrainTiles& tiles, int points, int64_t gx, int64_t gz) {
    const int64_t tx = floor_div(gx, points), tz = floor_div(gz, points);
    auto it = tiles.find({int(tx), int(tz)});
    return it != tiles.end() && !it->second->bare.empty() && it->second->bare[size_t((gz - tz * points) * points + (gx - tx * points))];
}

// Between the 4 points around x, z.
template <class At>
double between(double step, double x, double z, At at) {
    const double fx = std::floor(x / step), fz = std::floor(z / step), tx = x / step - fx, tz = z / step - fz;
    const int64_t gx = int64_t(fx), gz = int64_t(fz);
    const double a = at(gx, gz), b = at(gx + 1, gz), c = at(gx, gz + 1), d = at(gx + 1, gz + 1);
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * tz;
}

// The chunks that use point (gx, gz): its tile's chunk, and the ones before it when it is on their far edge.
void chunks_of_point(int points, int64_t gx, int64_t gz, std::set<TileKey>& out) {
    const int64_t tx = floor_div(gx, points), tz = floor_div(gz, points);
    const bool first_x = gx == tx * points, first_z = gz == tz * points;
    out.insert({int(tx), int(tz)});
    if (first_x) out.insert({int(tx - 1), int(tz)});
    if (first_z) out.insert({int(tx), int(tz - 1)});
    if (first_x && first_z) out.insert({int(tx - 1), int(tz - 1)});
}

uint64_t mix(uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    return x ^ (x >> 31);
}

}  // namespace

double layer_point(const TerrainLayer& l, int64_t gx, int64_t gz) { return cm_of(l.tiles, l.points, gx, gz) / 100.0; }

double layer_height(const TerrainLayer& l, double step, double x, double z) {
    return l.tiles.empty() ? 0 : between(step, x, z, [&](int64_t gx, int64_t gz) { return layer_point(l, gx, gz); });
}

double firm_point(const TerrainLayer& l, int64_t gx, int64_t gz) { return firm_of(l.tiles, l.points, gx, gz) / 100.0; }

bool bare_at(const TerrainLayer& l, double step, double x, double z) {
    return !l.tiles.empty() && bare_of(l.tiles, l.points, int64_t(std::floor(x / step + 0.5)), int64_t(std::floor(z / step + 0.5)));
}

double firm_height(const TerrainLayer& l, double step, double x, double z) {
    return l.tiles.empty() ? 0 : between(step, x, z, [&](int64_t gx, int64_t gz) { return firm_point(l, gx, gz); });
}

uint64_t layer_stamp(const TerrainLayer* l, int cx, int cz) {
    if (!l) return 0;
    uint64_t h = 0;
    for (int k = 0; k < 4; k++) {
        auto it = l->tiles.find({cx + (k & 1), cz + (k >> 1)});
        h = mix(h ^ (it == l->tiles.end() ? 0 : it->second->version) ^ uint64_t(k) << 40);
    }
    return h;
}

std::string tile_path(TileKey k) { return "terrain/" + std::to_string(k.first) + "_" + std::to_string(k.second) + ".ter"; }

bool tile_of(const std::string& file_name, TileKey& out) {
    int a, b;
    char tail[8] = {};
    if (std::sscanf(file_name.c_str(), "%d_%d.%7s", &a, &b, tail) != 3 || std::string(tail) != "ter") return false;
    out = {a, b};
    return true;
}

// Text: a comment line, then one line per row of centimeters; "N*v" repeats v N times (most points are 0).
std::string write_tile(const TerrainTile& t, int points) {
    std::string s = "-- escultura do terreno (centimetros somados ao terreno das regras), feita pelo editor\n";
    auto rows = [&](const auto& all) {
        for (int j = 0; j < points; j++) {
            const auto* row = &all[size_t(j) * size_t(points)];
            for (int i = 0; i < points;) {
                int n = 1;
                while (i + n < points && row[i + n] == row[i]) n++;
                if (i) s += ' ';
                s += (n > 1 ? std::to_string(n) + "*" : "") + std::to_string(int(row[i]));
                i += n;
            }
            s += '\n';
        }
    };
    rows(t.cm);
    if (!t.firm.empty()) rows(t.firm);  // after the heights: how firm each point is
    if (!t.bare.empty()) {              // and where no tree grows
        if (t.firm.empty()) rows(std::vector<uint8_t>(t.cm.size(), 0));
        rows(t.bare);
    }
    return s;
}

std::string read_tile(const std::string& text, int points, TerrainTile& out) {
    std::istringstream in(text);
    std::string line, word;
    std::getline(in, line);  // comment
    out.cm.clear(), out.firm.clear(), out.bare.clear();
    while (in >> word) {
        long n = 1, v;
        const size_t star = word.find('*');
        try {
            if (star != std::string::npos) n = std::stol(word.substr(0, star)), v = std::stol(word.substr(star + 1));
            else v = std::stol(word);
        } catch (const std::exception&) {
            return "numero estranho: " + word;
        }
        if (n < 1 || v < -32768 || v > 32767) return "numero fora do limite: " + word;
        out.cm.insert(out.cm.end(), size_t(n), int16_t(v));
    }
    const size_t all = size_t(points) * size_t(points);
    if (out.cm.size() == 2 * all || out.cm.size() == 3 * all) {
        for (size_t k = all; k < out.cm.size(); k++) {
            const int most = k < 2 * all ? 100 : 1;
            if (out.cm[k] < 0 || out.cm[k] > most) return "chao firme ou limpo fora de 0 a " + std::to_string(most) + ": " + std::to_string(out.cm[k]);
            (k < 2 * all ? out.firm : out.bare).push_back(uint8_t(out.cm[k]));
        }
        if (std::all_of(out.firm.begin(), out.firm.end(), [](uint8_t v) { return v == 0; })) out.firm.clear();
        out.cm.resize(all);
    }
    if (out.cm.size() != all)
        return std::to_string(out.cm.size()) + " pontos, esperava " + std::to_string(points * points);
    return "";
}

namespace {

struct Change {
    int64_t gx, gz;
    int16_t cm;
    uint8_t firm;
    bool bare;
};

// Puts the new heights in copies of the touched tiles; returns the chunks whose ground changed.
std::vector<TileKey> put_changes(TerrainTiles& tiles, int points, const std::vector<Change>& changes, uint32_t& version) {
    std::map<TileKey, std::shared_ptr<TerrainTile>> fresh;  // copies of the touched tiles
    std::set<TileKey> chunks;
    for (const Change& c : changes) {
        const TileKey k{int(floor_div(c.gx, points)), int(floor_div(c.gz, points))};
        auto& t = fresh[k];
        if (!t) {
            auto it = tiles.find(k);
            t = it == tiles.end() ? std::make_shared<TerrainTile>() : std::make_shared<TerrainTile>(*it->second);
            if (t->cm.empty()) t->cm.assign(size_t(points) * size_t(points), 0);
            t->version = ++version;
        }
        const size_t at = size_t((c.gz - int64_t(k.second) * points) * points + (c.gx - int64_t(k.first) * points));
        t->cm[at] = c.cm;
        if (c.firm && t->firm.empty()) t->firm.assign(t->cm.size(), 0);
        if (!t->firm.empty()) t->firm[at] = c.firm;
        if (c.bare && t->bare.empty()) t->bare.assign(t->cm.size(), 0);
        if (!t->bare.empty()) t->bare[at] = c.bare;
        chunks_of_point(points, c.gx, c.gz, chunks);
    }
    for (auto& [k, t] : fresh) {
        if (std::all_of(t->firm.begin(), t->firm.end(), [](uint8_t v) { return v == 0; })) t->firm.clear();
        if (std::all_of(t->bare.begin(), t->bare.end(), [](uint8_t v) { return v == 0; })) t->bare.clear();
        if (std::all_of(t->cm.begin(), t->cm.end(), [](int16_t v) { return v == 0; }) && t->firm.empty() && t->bare.empty()) tiles.erase(k);
        else tiles[k] = t;
    }
    return {chunks.begin(), chunks.end()};
}

}  // namespace

std::vector<TileKey> sculpt(TerrainTiles& tiles, const TerrainConfig& rules, const std::string& mode, double x, double z,
                            double radius, double amount, double level, uint32_t& version, std::string& problem) {
    problem.clear();
    const int points = rules.samples - 1;
    const double step = rules.chunk / points;
    TerrainConfig bare = rules;  // the rules alone: the layer is in 'tiles'
    bare.layer = nullptr, bare.roads = nullptr;  // the roads come after the sculpting: counted here, they would come twice
    const bool trees = mode == "clear" || mode == "grow";
    if (!trees && mode != "raise" && mode != "lower" && mode != "smooth" && mode != "flatten") {
        problem = "pincel '" + mode + "' nao existe (raise, lower, smooth, flatten, clear, grow)";
        return {};
    }
    if (radius <= 0 || radius > 64) {
        problem = "raio entre 0 e 64 m";
        return {};
    }
    auto height = [&](int64_t gx, int64_t gz) {  // the ground there now: rules + layer
        return terrain_height(bare, double(gx) * step, double(gz) * step) + cm_of(tiles, points, gx, gz) / 100.0;
    };
    const int64_t x0 = int64_t(std::floor((x - radius) / step)), x1 = int64_t(std::ceil((x + radius) / step));
    const int64_t z0 = int64_t(std::floor((z - radius) / step)), z1 = int64_t(std::ceil((z + radius) / step));
    std::vector<Change> changes;  // all computed from the ground before this dab
    for (int64_t gz = z0; gz <= z1; gz++)
        for (int64_t gx = x0; gx <= x1; gx++) {
            const double dx = double(gx) * step - x, dz = double(gz) * step - z, d2 = (dx * dx + dz * dz) / (radius * radius);
            if (d2 >= 1) continue;
            const bool bare_now = bare_of(tiles, points, gx, gz);
            if (trees) {
                if (bare_now != (mode == "clear"))
                    changes.push_back({gx, gz, cm_of(tiles, points, gx, gz), uint8_t(firm_of(tiles, points, gx, gz)), mode == "clear"});
                continue;
            }
            const double w = (1 - d2) * (1 - d2);  // soft edge
            const double h = height(gx, gz);
            double delta = 0;
            if (mode == "raise") delta = amount * w;
            else if (mode == "lower") delta = -amount * w;
            else {
                const double target = mode == "flatten" ? level
                                                        : (height(gx - 1, gz) + height(gx + 1, gz) + height(gx, gz - 1) + height(gx, gz + 1)) / 4;
                delta = (target - h) * w * std::clamp(amount, 0.0, 1.0);
            }
            const int old = cm_of(tiles, points, gx, gz);
            const int now = std::clamp(old + int(std::lround(delta * 100)), -32768, 32767);
            const int held = firm_of(tiles, points, gx, gz);
            const int firm = mode == "smooth" ? int(held * (1 - w * std::clamp(amount, 0.0, 1.0))) : held;
            if (now != old || firm != held) changes.push_back({gx, gz, int16_t(now), uint8_t(firm), bare_now});
        }
    return put_changes(tiles, points, changes, version);
}

std::vector<TileKey> level_ground(TerrainTiles& tiles, const TerrainConfig& rules, const std::vector<GroundBox>& boxes, double level,
                                  double margin, double blend, uint32_t& version) {
    const int points = rules.samples - 1;
    const double step = rules.chunk / points;
    TerrainConfig bare = rules;
    bare.layer = nullptr, bare.roads = nullptr;
    const double far = std::max(blend, 12.0);
    double x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9;
    for (const GroundBox& b : boxes) {
        const double r = std::hypot(b.half_x, b.half_z) + margin + far;
        x0 = std::min(x0, b.x - r), x1 = std::max(x1, b.x + r), z0 = std::min(z0, b.z - r), z1 = std::max(z1, b.z + r);
    }
    std::vector<Change> changes;
    if (boxes.empty()) return {};
    for (int64_t gz = int64_t(std::floor(z0 / step)); gz <= int64_t(std::ceil(z1 / step)); gz++)
        for (int64_t gx = int64_t(std::floor(x0 / step)); gx <= int64_t(std::ceil(x1 / step)); gx++) {
            const double x = double(gx) * step, z = double(gz) * step;
            double away = 1e9;
            for (const GroundBox& b : boxes) {
                const double c = std::cos(b.yaw), s = std::sin(b.yaw), dx = x - b.x, dz = z - b.z;
                const double u = std::fabs(c * dx - s * dz) - b.half_x, v = std::fabs(s * dx + c * dz) - b.half_z;
                away = std::min(away, std::hypot(std::max(u, 0.0), std::max(v, 0.0)));
            }
            if (away >= margin + far) continue;
            const int old = cm_of(tiles, points, gx, gz), held = firm_of(tiles, points, gx, gz);
            const double h = terrain_height(bare, x, z) + old / 100.0;
            auto ease = [&](double over) {
                const double t = std::clamp(1 - (away - margin) / over, 0.0, 1.0);
                return t * t * (3 - 2 * t);
            };
            const double w = ease(std::clamp(1.5 * std::fabs(level - h), blend, far));
            const int firm = std::max(held, int(std::lround(100 * ease(4))));
            const int now = std::clamp(old + int(std::lround((level - h) * w * 100)), -32768, 32767);
            const bool was = bare_of(tiles, points, gx, gz), empty = was || away <= margin;
            if (now != old || firm != held || was != empty) changes.push_back({gx, gz, int16_t(now), uint8_t(firm), empty});
        }
    return put_changes(tiles, points, changes, version);
}

std::vector<TileKey> changed_chunks(const TerrainTiles& a, const TerrainTiles& b) {
    std::set<TileKey> keys, chunks;
    for (const auto& [k, t] : a) keys.insert(k);
    for (const auto& [k, t] : b) keys.insert(k);
    for (const TileKey& k : keys) {
        auto ia = a.find(k), ib = b.find(k);
        const bool same = ia != a.end() && ib != b.end() ? ia->second == ib->second : ia == a.end() && ib == b.end();
        if (same) continue;
        for (int d = 0; d < 4; d++) chunks.insert({k.first - (d & 1), k.second - (d >> 1)});
    }
    return {chunks.begin(), chunks.end()};
}
