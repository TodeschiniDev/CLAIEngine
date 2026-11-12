// Caminhos (Recast & Detour 1.6.0, zlib). Mapa feito ao carregar a fase; consultas dentro do passo.
// Determinismo: o mapa so tem caixas alinhadas aos eixos (o cosf do Recast nao muda o resultado), o qsort
// do Recast/Detour foi trocado por uma ordenacao estavel (recast_ajuste.h) e o teste compara Windows x Linux.
#include "navegacao.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshBuilder.h"
#include "DetourNavMeshQuery.h"
#include "Recast.h"
#include <cmath>

namespace {

constexpr int MAX_POLIGONOS_CAMINHO = 256;
constexpr int MAX_PONTOS = 64;

// Uma caixa vira 8 cantos e 12 triangulos (virados para fora: o de cima conta como chao).
void triangulos(const CaixaFixa& c, std::vector<float>& v, std::vector<int>& t) {
    const int base = int(v.size() / 3);
    for (int i = 0; i < 8; i++) {
        v.push_back(float(c.centro.x + ((i & 1) ? c.meia : -c.meia)));
        v.push_back(float(c.centro.y + ((i & 2) ? c.meia : -c.meia)));
        v.push_back(float(c.centro.z + ((i & 4) ? c.meia : -c.meia)));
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

struct Navegacao::Dados {
    dtNavMesh* mapa = nullptr;
    dtNavMeshQuery* consulta = nullptr;
    dtQueryFilter filtro;
    uint64_t impressao = 0;
    int poligonos = 0;
    ~Dados() {
        dtFreeNavMeshQuery(consulta);
        dtFreeNavMesh(mapa);
    }
};

Navegacao::Navegacao() : d(std::make_unique<Dados>()) {}
Navegacao::~Navegacao() = default;
bool Navegacao::pronta() const { return d->consulta != nullptr; }
uint64_t Navegacao::impressao() const { return d->impressao; }
int Navegacao::poligonos() const { return d->poligonos; }

std::string Navegacao::construir(const std::vector<CaixaFixa>& caixas, const ConfigNavegacao& cfg) {
    d = std::make_unique<Dados>();
    std::vector<float> v;
    std::vector<int> t;
    double topo = 0;
    for (const CaixaFixa& c : caixas) triangulos(c, v, t), topo = std::fmax(topo, c.centro.y + c.meia);
    if (t.empty()) return "a fase nao tem objetos parados para andar em cima";
    const int nv = int(v.size() / 3), nt = int(t.size() / 3);

    rcConfig rc{};
    rc.cs = float(cfg.celula), rc.ch = float(cfg.celula / 2);
    rc.walkableSlopeAngle = 45;
    rc.walkableHeight = int(std::ceil(cfg.altura / rc.ch));
    rc.walkableClimb = int(std::floor(cfg.degrau / rc.ch));
    rc.walkableRadius = int(std::ceil(cfg.raio / rc.cs));
    rc.maxEdgeLen = int(12 / rc.cs);
    rc.maxSimplificationError = 1.3f;
    rc.minRegionArea = 8 * 8, rc.mergeRegionArea = 20 * 20;
    rc.maxVertsPerPoly = 6;
    rc.detailSampleDist = rc.cs * 6, rc.detailSampleMaxError = rc.ch;
    rc.bmin[0] = rc.bmin[2] = float(-cfg.tamanho), rc.bmin[1] = -1;
    rc.bmax[0] = rc.bmax[2] = float(cfg.tamanho), rc.bmax[1] = float(topo + cfg.altura + 1);
    rcCalcGridSize(rc.bmin, rc.bmax, rc.cs, &rc.width, &rc.height);

    rcContext ctx(false);
    rcHeightfield* hf = rcAllocHeightfield();
    rcCompactHeightfield* chf = rcAllocCompactHeightfield();
    rcContourSet* contornos = rcAllocContourSet();
    rcPolyMesh* pm = rcAllocPolyMesh();
    rcPolyMeshDetail* dm = rcAllocPolyMeshDetail();
    std::vector<unsigned char> areas(size_t(nt), 0);
    std::string erro;
    if (!rcCreateHeightfield(&ctx, *hf, rc.width, rc.height, rc.bmin, rc.bmax, rc.cs, rc.ch)) erro = "sem memoria";
    if (erro.empty()) {
        rcMarkWalkableTriangles(&ctx, rc.walkableSlopeAngle, v.data(), nv, t.data(), nt, areas.data());
        if (!rcRasterizeTriangles(&ctx, v.data(), nv, t.data(), areas.data(), nt, *hf, rc.walkableClimb)) erro = "rasterizar";
    }
    if (erro.empty()) {
        rcFilterLowHangingWalkableObstacles(&ctx, rc.walkableClimb, *hf);
        rcFilterLedgeSpans(&ctx, rc.walkableHeight, rc.walkableClimb, *hf);
        rcFilterWalkableLowHeightSpans(&ctx, rc.walkableHeight, *hf);
        if (!rcBuildCompactHeightfield(&ctx, rc.walkableHeight, rc.walkableClimb, *hf, *chf) ||
            !rcErodeWalkableArea(&ctx, rc.walkableRadius, *chf) || !rcBuildDistanceField(&ctx, *chf) ||
            !rcBuildRegions(&ctx, *chf, 0, rc.minRegionArea, rc.mergeRegionArea))
            erro = "regioes";
    }
    if (erro.empty() && (!rcBuildContours(&ctx, *chf, rc.maxSimplificationError, rc.maxEdgeLen, *contornos) ||
                         !rcBuildPolyMesh(&ctx, *contornos, rc.maxVertsPerPoly, *pm) ||
                         !rcBuildPolyMeshDetail(&ctx, *pm, *chf, rc.detailSampleDist, rc.detailSampleMaxError, *dm)))
        erro = "poligonos";
    if (erro.empty() && pm->npolys == 0) erro = "nenhum lugar onde andar (o raio ou a altura sao grandes demais?)";

    unsigned char* dados = nullptr;
    int tam = 0;
    if (erro.empty()) {
        for (int i = 0; i < pm->npolys; i++) pm->flags[i] = pm->areas[i] == RC_WALKABLE_AREA ? 1 : 0;
        dtNavMeshCreateParams p{};
        p.verts = pm->verts, p.vertCount = pm->nverts, p.polys = pm->polys, p.polyAreas = pm->areas;
        p.polyFlags = pm->flags, p.polyCount = pm->npolys, p.nvp = pm->nvp;
        p.detailMeshes = dm->meshes, p.detailVerts = dm->verts, p.detailVertsCount = dm->nverts;
        p.detailTris = dm->tris, p.detailTriCount = dm->ntris;
        p.walkableHeight = float(cfg.altura), p.walkableRadius = float(cfg.raio), p.walkableClimb = float(cfg.degrau);
        rcVcopy(p.bmin, pm->bmin), rcVcopy(p.bmax, pm->bmax);
        p.cs = rc.cs, p.ch = rc.ch, p.buildBvTree = true;
        if (!dtCreateNavMeshData(&p, &dados, &tam)) erro = "montar o mapa";
        d->poligonos = pm->npolys;
    }
    rcFreeHeightField(hf), rcFreeCompactHeightfield(chf), rcFreeContourSet(contornos);
    rcFreePolyMesh(pm), rcFreePolyMeshDetail(dm);
    if (!erro.empty()) return erro;

    d->impressao = fnv(dados, tam);  // antes do init, que liga os poligonos dentro dos mesmos bytes
    d->mapa = dtAllocNavMesh();
    d->consulta = dtAllocNavMeshQuery();
    if (dtStatusFailed(d->mapa->init(dados, tam, DT_TILE_FREE_DATA)) || dtStatusFailed(d->consulta->init(d->mapa, 2048))) {
        d = std::make_unique<Dados>();
        return "iniciar o Detour";
    }
    return "";
}

std::vector<Vetor> Navegacao::caminho(Vetor de, Vetor para) const {
    std::vector<Vetor> r;
    if (!pronta()) return r;
    const float a[3] = {float(de.x), float(de.y), float(de.z)}, b[3] = {float(para.x), float(para.y), float(para.z)};
    const float folga[3] = {2, 4, 2};  // quanto procurar em volta do ponto pelo chao mais perto
    dtPolyRef ra = 0, rb = 0;
    float pa[3], pb[3];
    d->consulta->findNearestPoly(a, folga, &d->filtro, &ra, pa);
    d->consulta->findNearestPoly(b, folga, &d->filtro, &rb, pb);
    if (!ra || !rb) return r;
    dtPolyRef polis[MAX_POLIGONOS_CAMINHO];
    int np = 0;
    d->consulta->findPath(ra, rb, pa, pb, &d->filtro, polis, &np, MAX_POLIGONOS_CAMINHO);
    if (np == 0) return r;
    // Caminho parcial (destino inalcancavel): vai ate o ponto mais perto dele.
    if (polis[np - 1] != rb) d->consulta->closestPointOnPoly(polis[np - 1], b, pb, nullptr);
    float pts[MAX_PONTOS * 3];
    int n = 0;
    d->consulta->findStraightPath(pa, pb, polis, np, pts, nullptr, nullptr, &n, MAX_PONTOS);
    for (int i = 0; i < n; i++) r.push_back({pts[i * 3], pts[i * 3 + 1], pts[i * 3 + 2]});
    return r;
}
