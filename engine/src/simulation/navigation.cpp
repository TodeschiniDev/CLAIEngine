// Caminhos (Recast & Detour 1.6.0, zlib). Mapa feito ao carregar a fase; consultas dentro do passo.
// Determinism: Recast/Detour qsort replaced by a stable sort (recast_config.h); CI compares Windows x Linux.
#include "navigation.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshBuilder.h"
#include "DetourNavMeshQuery.h"
#include "Recast.h"
#include <cmath>

namespace {

constexpr unsigned short OPEN = 1, SHUT = 2;  // a polygon's flag
constexpr int MAX_PATH_POLYS = 256;
constexpr int MAX_POINTS = 64;
constexpr size_t MAX_ZONES = 62;  // area numbers below the plain walkable one (63)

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

std::string Navigation::build(const std::vector<float>& v, const std::vector<int>& t, const NavConfig& cfg,
                              const std::vector<NavZone>& zones) {
    d = std::make_unique<Impl>();
    if (t.empty()) return "a fase nao tem chao nem objetos parados para andar em cima";
    double low = v[1], top = v[1];
    for (size_t i = 1; i < v.size(); i += 3) low = std::fmin(low, v[i]), top = std::fmax(top, v[i]);
    const int nv = int(v.size() / 3), nt = int(t.size() / 3);

    rcConfig rc{};
    rc.cs = float(cfg.cell), rc.ch = float(cfg.cell / 2);
    rc.walkableSlopeAngle = float(cfg.slope);
    rc.walkableHeight = int(std::ceil(cfg.height / rc.ch));
    rc.walkableClimb = int(std::floor(cfg.step_height / rc.ch));
    rc.walkableRadius = int(std::ceil(cfg.radius / rc.cs));
    rc.maxEdgeLen = int(12 / rc.cs);
    rc.maxSimplificationError = 1.3f;
    rc.minRegionArea = 8 * 8, rc.mergeRegionArea = 20 * 20;
    rc.maxVertsPerPoly = 6;
    rc.detailSampleDist = rc.cs * 6, rc.detailSampleMaxError = rc.ch;
    rc.bmin[0] = float(cfg.x - cfg.size), rc.bmin[2] = float(cfg.z - cfg.size), rc.bmin[1] = float(low - 1);
    rc.bmax[0] = float(cfg.x + cfg.size), rc.bmax[2] = float(cfg.z + cfg.size), rc.bmax[1] = float(top + cfg.height + 1);
    rcCalcGridSize(rc.bmin, rc.bmax, rc.cs, &rc.width, &rc.height);

    rcContext ctx(false);
    rcHeightfield* hf = rcAllocHeightfield();
    rcCompactHeightfield* chf = rcAllocCompactHeightfield();
    rcContourSet* contours = rcAllocContourSet();
    rcPolyMesh* pm = rcAllocPolyMesh();
    rcPolyMeshDetail* dm = rcAllocPolyMeshDetail();
    std::vector<unsigned char> areas(size_t(nt), 0);
    std::string error;
    if (!rcCreateHeightfield(&ctx, *hf, rc.width, rc.height, rc.bmin, rc.bmax, rc.cs, rc.ch)) error = "sem memoria";
    if (error.empty()) {
        rcMarkWalkableTriangles(&ctx, rc.walkableSlopeAngle, v.data(), nv, t.data(), nt, areas.data());
        if (!rcRasterizeTriangles(&ctx, v.data(), nv, t.data(), areas.data(), nt, *hf, rc.walkableClimb)) error = "rasterizar";
    }
    if (error.empty()) {
        rcFilterLowHangingWalkableObstacles(&ctx, rc.walkableClimb, *hf);
        rcFilterLedgeSpans(&ctx, rc.walkableHeight, rc.walkableClimb, *hf);
        rcFilterWalkableLowHeightSpans(&ctx, rc.walkableHeight, *hf);
        if (!rcBuildCompactHeightfield(&ctx, rc.walkableHeight, rc.walkableClimb, *hf, *chf) ||
            !rcErodeWalkableArea(&ctx, rc.walkableRadius, *chf))
            error = "regioes";
        for (size_t i = 0; i < zones.size() && i < MAX_ZONES && error.empty(); i++) {  // each one its own area: whole polygons
            float corners[12];
            for (int k = 0; k < 4; k++) corners[k * 3] = float(zones[i].x[k]), corners[k * 3 + 1] = 0, corners[k * 3 + 2] = float(zones[i].z[k]);
            rcMarkConvexPolyArea(&ctx, corners, 4, float(zones[i].low), float(zones[i].high), (unsigned char)(i + 1), *chf);
        }
        if (error.empty() && (!rcBuildDistanceField(&ctx, *chf) ||
            !rcBuildRegions(&ctx, *chf, 0, rc.minRegionArea, rc.mergeRegionArea)))
            error = "regioes";
    }
    if (error.empty() && (!rcBuildContours(&ctx, *chf, rc.maxSimplificationError, rc.maxEdgeLen, *contours) ||
                         !rcBuildPolyMesh(&ctx, *contours, rc.maxVertsPerPoly, *pm) ||
                         !rcBuildPolyMeshDetail(&ctx, *pm, *chf, rc.detailSampleDist, rc.detailSampleMaxError, *dm)))
        error = "poligonos";
    if (error.empty() && pm->npolys == 0) error = "nenhum lugar onde andar (o raio ou a altura sao grandes demais?)";

    unsigned char* data = nullptr;
    int len = 0;
    if (error.empty()) {
        for (int i = 0; i < pm->npolys; i++) pm->flags[i] = pm->areas[i] != RC_NULL_AREA ? OPEN : 0;
        dtNavMeshCreateParams p{};
        p.verts = pm->verts, p.vertCount = pm->nverts, p.polys = pm->polys, p.polyAreas = pm->areas;
        p.polyFlags = pm->flags, p.polyCount = pm->npolys, p.nvp = pm->nvp;
        p.detailMeshes = dm->meshes, p.detailVerts = dm->verts, p.detailVertsCount = dm->nverts;
        p.detailTris = dm->tris, p.detailTriCount = dm->ntris;
        p.walkableHeight = float(cfg.height), p.walkableRadius = float(cfg.radius), p.walkableClimb = float(cfg.step_height);
        rcVcopy(p.bmin, pm->bmin), rcVcopy(p.bmax, pm->bmax);
        p.cs = rc.cs, p.ch = rc.ch, p.buildBvTree = true;
        if (!dtCreateNavMeshData(&p, &data, &len)) error = "montar o mapa";
        d->polygons = pm->npolys;
    }
    rcFreeHeightField(hf), rcFreeCompactHeightfield(chf), rcFreeContourSet(contours);
    rcFreePolyMesh(pm), rcFreePolyMeshDetail(dm);
    if (!error.empty()) return error;

    d->fingerprint = fnv(data, len);  // before init, which links polygons inside the same bytes
    d->mask = dtAllocNavMesh();
    d->query = dtAllocNavMeshQuery();
    if (dtStatusFailed(d->mask->init(data, len, DT_TILE_FREE_DATA)) || dtStatusFailed(d->query->init(d->mask, 2048))) {
        d = std::make_unique<Impl>();
        return "iniciar o Detour";
    }
    return "";
}

void Navigation::shut(int zone, bool shut) {
    if (!ready() || zone < 0 || size_t(zone) >= MAX_ZONES) return;
    if (d->closed.size() <= size_t(zone)) d->closed.resize(size_t(zone) + 1, 0);
    if (bool(d->closed[size_t(zone)]) == shut) return;
    d->closed[size_t(zone)] = shut;
    const dtNavMesh& mesh = *d->mask;
    const dtMeshTile* tile = mesh.getTile(0);
    const dtPolyRef base = mesh.getPolyRefBase(tile);
    for (int i = 0; i < tile->header->polyCount; i++)
        if (tile->polys[i].getArea() == zone + 1) d->mask->setPolyFlags(base | dtPolyRef(i), shut ? SHUT : OPEN);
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
