// Caminhos (Recast & Detour 1.6.0, zlib). Mapa feito ao carregar a fase; consultas dentro do passo.
// Determinismo: o mapa so tem caixas alinhadas aos eixos (o cosf do Recast nao muda o resultado), o qsort
// do Recast/Detour foi trocado por uma ordenacao estavel (recast_config.h) e o teste compara Windows x Linux.
#include "navigation.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshBuilder.h"
#include "DetourNavMeshQuery.h"
#include "Recast.h"
#include <cmath>

namespace {

constexpr int MAX_PATH_POLYS = 256;
constexpr int MAX_POINTS = 64;

// Uma caixa vira 8 cantos e 12 triangulos (virados para fora: o de cima conta como chao).
void triangles(const StaticBox& c, std::vector<float>& v, std::vector<int>& t) {
    const int base = int(v.size() / 3);
    for (int i = 0; i < 8; i++) {
        v.push_back(float(c.center.x + ((i & 1) ? c.half : -c.half)));
        v.push_back(float(c.center.y + ((i & 2) ? c.half : -c.half)));
        v.push_back(float(c.center.z + ((i & 4) ? c.half : -c.half)));
    }
    // cantos: bit 1 = x+, bit 2 = y+, bit 4 = z+
    static const int faces[12][3] = {{2, 6, 7}, {2, 7, 3},   // cima
                                     {0, 1, 5}, {0, 5, 4},   // baixo
                                     {0, 2, 3}, {0, 3, 1},   // z-
                                     {4, 5, 7}, {4, 7, 6},   // z+
                                     {0, 4, 6}, {0, 6, 2},   // x-
                                     {1, 3, 7}, {1, 7, 5}};  // x+
    for (const auto& f : faces)
        for (int k : f) t.push_back(base + k);
}

uint64_t fnv(const unsigned char* p, int n) {
    uint64_t h = 1469598103934665603ull;
    for (int i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211ull;
    return h;
}

}  // namespace

struct Navigation::Impl {
    dtNavMesh* mask = nullptr;
    dtNavMeshQuery* query = nullptr;
    dtQueryFilter filter;
    uint64_t fingerprint = 0;
    int polygons = 0;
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

std::string Navigation::build(const std::vector<StaticBox>& boxes, const NavConfig& cfg) {
    d = std::make_unique<Impl>();
    std::vector<float> v;
    std::vector<int> t;
    double top = 0;
    for (const StaticBox& c : boxes) triangles(c, v, t), top = std::fmax(top, c.center.y + c.half);
    if (t.empty()) return "a fase nao tem objetos parados para andar em cima";
    const int nv = int(v.size() / 3), nt = int(t.size() / 3);

    rcConfig rc{};
    rc.cs = float(cfg.cell), rc.ch = float(cfg.cell / 2);
    rc.walkableSlopeAngle = 45;
    rc.walkableHeight = int(std::ceil(cfg.height / rc.ch));
    rc.walkableClimb = int(std::floor(cfg.step_height / rc.ch));
    rc.walkableRadius = int(std::ceil(cfg.radius / rc.cs));
    rc.maxEdgeLen = int(12 / rc.cs);
    rc.maxSimplificationError = 1.3f;
    rc.minRegionArea = 8 * 8, rc.mergeRegionArea = 20 * 20;
    rc.maxVertsPerPoly = 6;
    rc.detailSampleDist = rc.cs * 6, rc.detailSampleMaxError = rc.ch;
    rc.bmin[0] = rc.bmin[2] = float(-cfg.size), rc.bmin[1] = -1;
    rc.bmax[0] = rc.bmax[2] = float(cfg.size), rc.bmax[1] = float(top + cfg.height + 1);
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
            !rcErodeWalkableArea(&ctx, rc.walkableRadius, *chf) || !rcBuildDistanceField(&ctx, *chf) ||
            !rcBuildRegions(&ctx, *chf, 0, rc.minRegionArea, rc.mergeRegionArea))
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
        for (int i = 0; i < pm->npolys; i++) pm->flags[i] = pm->areas[i] == RC_WALKABLE_AREA ? 1 : 0;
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

    d->fingerprint = fnv(data, len);  // antes do init, que liga os poligonos dentro dos mesmos bytes
    d->mask = dtAllocNavMesh();
    d->query = dtAllocNavMeshQuery();
    if (dtStatusFailed(d->mask->init(data, len, DT_TILE_FREE_DATA)) || dtStatusFailed(d->query->init(d->mask, 2048))) {
        d = std::make_unique<Impl>();
        return "iniciar o Detour";
    }
    return "";
}

std::vector<Vector3> Navigation::path(Vector3 from, Vector3 to) const {
    std::vector<Vector3> r;
    if (!ready()) return r;
    const float a[3] = {float(from.x), float(from.y), float(from.z)}, b[3] = {float(to.x), float(to.y), float(to.z)};
    const float extents[3] = {2, 4, 2};  // quanto procurar em volta do ponto pelo chao mais perto
    dtPolyRef ra = 0, rb = 0;
    float pa[3], pb[3];
    d->query->findNearestPoly(a, extents, &d->filter, &ra, pa);
    d->query->findNearestPoly(b, extents, &d->filter, &rb, pb);
    if (!ra || !rb) return r;
    dtPolyRef polys[MAX_PATH_POLYS];
    int np = 0;
    d->query->findPath(ra, rb, pa, pb, &d->filter, polys, &np, MAX_PATH_POLYS);
    if (np == 0) return r;
    // Caminho parcial (destino inalcancavel): vai ate o ponto mais perto dele.
    if (polys[np - 1] != rb) d->query->closestPointOnPoly(polys[np - 1], b, pb, nullptr);
    float pts[MAX_POINTS * 3];
    int n = 0;
    d->query->findStraightPath(pa, pb, polys, np, pts, nullptr, nullptr, &n, MAX_POINTS);
    for (int i = 0; i < n; i++) r.push_back({pts[i * 3], pts[i * 3 + 1], pts[i * 3 + 2]});
    return r;
}
