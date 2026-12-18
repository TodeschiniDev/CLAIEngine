// Caminhos (Recast & Detour 1.6.0, zlib). Mapa feito ao carregar a fase; consultas dentro do passo.
// Determinism: Recast/Detour qsort replaced by a stable sort (recast_config.h); CI compares Windows x Linux.
#include "navigation.h"
#include "nav_piece.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshBuilder.h"
#include "DetourNavMeshQuery.h"
#include "Recast.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <thread>

namespace {

constexpr int MAX_PATH_POLYS = 256;
constexpr int MAX_POINTS = 64;

// A box becomes 8 corners and 12 outward triangles (the top counts as floor).
uint64_t fnv(const unsigned char* p, int n) {
    uint64_t h = 1469598103934665603ull;
    for (int i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211ull;
    return h;
}

}  // namespace

struct Navigation::Impl {
    dtNavMesh* mask = nullptr;
    dtNavMeshQuery* query = nullptr;
    dtQueryFilter open, any;  // only what is open; also the shut gates
    uint64_t fingerprint = 0;
    int polygons = 0;
    std::vector<char> closed;  // per zone
    Impl() { open.setIncludeFlags(OPEN), any.setIncludeFlags(OPEN | SHUT); }
    ~Impl() {
        dtFreeNavMeshQuery(query);
        dtFreeNavMesh(mask);
    }
};

Navigation::Navigation() : d(std::make_unique<Impl>()) {}
Navigation::~Navigation() = default;
bool Navigation::ready() const { return d->query != nullptr; }
uint64_t Navigation::fingerprint() const { return d->fingerprint; }
int Navigation::polygons() const { return d->polygons; }
int Navigation::rebuilt() const { return rebuilt_; }

namespace {

uint64_t mix(uint64_t h, const void* p, size_t n) {
    auto* b = static_cast<const unsigned char*>(p);
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 1099511628211ull;
    return h;
}

}  // namespace

std::string Navigation::build(const std::vector<float>& v, const std::vector<int>& t, const NavConfig& cfg,
                              const std::vector<NavZone>& zones) {
    rebuilt_ = 0;
    if (t.empty()) {
        d = std::make_unique<Impl>(), pieces_.clear();
        return "a fase nao tem chao nem objetos parados para andar em cima";
    }
    double low = v[1], top = v[1];
    for (size_t i = 1; i < v.size(); i += 3) low = std::fmin(low, v[i]), top = std::fmax(top, v[i]);
    const Grid g = make_grid(cfg, low, top);

    // Which triangles touch which piece (by their box), in the order given.
    const size_t count = size_t(g.nx) * size_t(g.nz);
    std::vector<std::vector<int>> tris(count);
    if (count == 1) tris[0] = t;
    else {
        const double pad = g.rc.borderSize * double(g.rc.cs);
        for (size_t k = 0; k + 2 < t.size(); k += 3) {
            double x0 = 1e30, x1 = -1e30, z0 = 1e30, z1 = -1e30;
            for (size_t c = 0; c < 3; c++) {
                const float* p = &v[size_t(t[k + c]) * 3];
                x0 = std::fmin(x0, p[0]), x1 = std::fmax(x1, p[0]), z0 = std::fmin(z0, p[2]), z1 = std::fmax(z1, p[2]);
            }
            const int a = std::max(0, int(std::floor((x0 - pad - g.orig[0]) / g.side))), b = std::min(g.nx - 1, int(std::floor((x1 + pad - g.orig[0]) / g.side)));
            const int e = std::max(0, int(std::floor((z0 - pad - g.orig[2]) / g.side))), f = std::min(g.nz - 1, int(std::floor((z1 + pad - g.orig[2]) / g.side)));
            for (int tz = e; tz <= f; tz++)
                for (int tx = a; tx <= b; tx++) tris[size_t(tz) * size_t(g.nx) + size_t(tx)].insert(tris[size_t(tz) * size_t(g.nx) + size_t(tx)].end(), {t[k], t[k + 1], t[k + 2]});
        }
    }
    // What went into each piece: the settings, its triangles, the gates. Same as last time: kept as it was.
    uint64_t setup = mix(1469598103934665603ull, &g.rc, sizeof g.rc);
    setup = mix(setup, g.orig, sizeof g.orig), setup = mix(setup, &g.nx, sizeof g.nx);
    for (const NavZone& z : zones) setup = mix(setup, &z, sizeof z);
    const double numbers[] = {cfg.height, cfg.radius, cfg.step_height};
    setup = mix(setup, numbers, sizeof numbers);
    std::vector<Piece> next(count);
    std::vector<size_t> todo;
    for (size_t i = 0; i < count; i++) {
        uint64_t h = setup;
        for (int k : tris[i]) h = mix(h, &v[size_t(k) * 3], 3 * sizeof(float));
        next[i].input = h;
        if (i < pieces_.size() && pieces_.size() == count && pieces_[i].input == h) next[i] = pieces_[i];
        else todo.push_back(i);
    }
    // The pieces to make, side by side (each alone: the result is the same in any order, on any machine).
    std::vector<std::string> errors(count);
    std::atomic<size_t> at{0};
    auto work = [&] {
        for (size_t k; (k = at++) < todo.size();) {
            const size_t i = todo[k];
            const int tx = int(i % size_t(g.nx)), tz = int(i / size_t(g.nx));
            errors[i] = build_piece(piece_config(g, tx, tz), tx, tz, v, tris[i], zones, cfg, next[i]);
        }
    };
    std::vector<std::thread> crew;
    const size_t hands = std::min(todo.size(), size_t(std::max(1u, std::thread::hardware_concurrency())));
    for (size_t k = 1; k < hands; k++) crew.emplace_back(work);
    work();
    for (std::thread& h : crew) h.join();
    rebuilt_ = int(todo.size());
    d = std::make_unique<Impl>();
    for (const std::string& e : errors)
        if (!e.empty()) return pieces_.clear(), e;
    pieces_ = std::move(next);

    // All pieces into one mesh, always in the same order.
    uint64_t print = 1469598103934665603ull;
    int polys = 0, most = 1;
    for (const Piece& p : pieces_) print = mix(print, p.data.data(), p.data.size()), polys += p.polygons, most = std::max(most, p.polygons);
    if (polys == 0) return "nenhum lugar onde andar (o raio ou a altura sao grandes demais?)";
    d->fingerprint = print, d->polygons = polys;
    d->mask = dtAllocNavMesh();
    d->query = dtAllocNavMeshQuery();
    dtNavMeshParams np{};
    rcVcopy(np.orig, g.orig);
    np.tileWidth = np.tileHeight = float(g.side);
    np.maxTiles = int(count), np.maxPolys = most;
    bool ok = dtStatusSucceed(d->mask->init(&np));
    for (const Piece& p : pieces_) {
        if (!ok || p.data.empty()) continue;
        auto* copy = static_cast<unsigned char*>(dtAlloc(p.data.size(), DT_ALLOC_PERM));
        std::copy(p.data.begin(), p.data.end(), copy);
        ok = dtStatusSucceed(d->mask->addTile(copy, int(p.data.size()), DT_TILE_FREE_DATA, 0, nullptr));
        if (!ok) dtFree(copy);
    }
    if (!ok || dtStatusFailed(d->query->init(d->mask, 8192))) {
        d = std::make_unique<Impl>(), pieces_.clear();
        return "iniciar o Detour (pedacos demais? " + std::to_string(count) + ")";
    }
    return "";
}

void Navigation::shut(int zone, bool shut) {
    if (!ready() || zone < 0 || size_t(zone) >= MAX_ZONES) return;
    if (d->closed.size() <= size_t(zone)) d->closed.resize(size_t(zone) + 1, 0);
    if (bool(d->closed[size_t(zone)]) == shut) return;
    d->closed[size_t(zone)] = shut;
    const dtNavMesh& mesh = *d->mask;
    for (int k = 0; k < mesh.getMaxTiles(); k++) {
        const dtMeshTile* tile = mesh.getTile(k);
        if (!tile || !tile->header) continue;
        const dtPolyRef base = mesh.getPolyRefBase(tile);
        for (int i = 0; i < tile->header->polyCount; i++)
            if (tile->polys[i].getArea() == zone + 1) d->mask->setPolyFlags(base | dtPolyRef(i), shut ? SHUT : OPEN);
    }
}

std::vector<Vector3> Navigation::path(Vector3 from, Vector3 to, bool gates) const {
    std::vector<Vector3> r;
    if (!ready()) return r;
    const float a[3] = {float(from.x), float(from.y), float(from.z)}, b[3] = {float(to.x), float(to.y), float(to.z)};
    const dtQueryFilter& filter = gates ? d->any : d->open;
    const float extents[3] = {2, 4, 2};  // how far around the point to look for the nearest floor
    dtPolyRef ra = 0, rb = 0;
    float pa[3], pb[3];
    d->query->findNearestPoly(a, extents, &filter, &ra, pa);
    d->query->findNearestPoly(b, extents, &filter, &rb, pb);
    if (!ra || !rb) return r;
    dtPolyRef polys[MAX_PATH_POLYS];
    int np = 0;
    d->query->findPath(ra, rb, pa, pb, &filter, polys, &np, MAX_PATH_POLYS);
    if (np == 0) return r;
    // Caminho parcial (destino inalcancavel): vai ate o ponto mais perto dele.
    if (polys[np - 1] != rb) d->query->closestPointOnPoly(polys[np - 1], b, pb, nullptr);
    float pts[MAX_POINTS * 3];
    int n = 0;
    d->query->findStraightPath(pa, pb, polys, np, pts, nullptr, nullptr, &n, MAX_POINTS);
    for (int i = 0; i < n; i++) r.push_back({pts[i * 3], pts[i * 3 + 1], pts[i * 3 + 2]});
    return r;
}
