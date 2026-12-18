#include "nav_piece.h"
#include "DetourAlloc.h"
#include "DetourNavMeshBuilder.h"
#include <cmath>


Grid make_grid(const NavConfig& cfg, double low, double top) {
    Grid g;
    rcConfig& rc = g.rc;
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
    rcVcopy(g.orig, rc.bmin);
    if (2 * cfg.size > 1.5 * PIECE) {
        g.tile = int(std::round(PIECE / cfg.cell));
        g.side = g.tile * double(rc.cs);
        g.nx = g.nz = int(std::ceil(2 * cfg.size / g.side));
        rc.borderSize = rc.walkableRadius + 3;
        rc.tileSize = g.tile;
        rc.width = rc.height = g.tile + 2 * rc.borderSize;
    } else {
        rcCalcGridSize(rc.bmin, rc.bmax, rc.cs, &rc.width, &rc.height);
        g.side = 2 * cfg.size;
    }
    return g;
}

rcConfig piece_config(const Grid& g, int tx, int tz) {
    rcConfig rc = g.rc;
    if (!g.tile) return rc;
    const float pad = float(rc.borderSize) * rc.cs;
    rc.bmin[0] = g.orig[0] + float(tx * g.side) - pad, rc.bmin[2] = g.orig[2] + float(tz * g.side) - pad;
    rc.bmax[0] = g.orig[0] + float((tx + 1) * g.side) + pad, rc.bmax[2] = g.orig[2] + float((tz + 1) * g.side) + pad;
    return rc;
}

std::string build_piece(const rcConfig& rc, int tx, int tz, const std::vector<float>& v, const std::vector<int>& tris,
                        const std::vector<NavZone>& zones, const NavConfig& cfg, Piece& out) {
    const int nv = int(v.size() / 3), nt = int(tris.size() / 3);
    out.data.clear(), out.polygons = 0;
    if (nt == 0) return "";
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
        rcMarkWalkableTriangles(&ctx, rc.walkableSlopeAngle, v.data(), nv, tris.data(), nt, areas.data());
        if (!rcRasterizeTriangles(&ctx, v.data(), nv, tris.data(), areas.data(), nt, *hf, rc.walkableClimb)) error = "rasterizar";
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
            !rcBuildRegions(&ctx, *chf, rc.borderSize, rc.minRegionArea, rc.mergeRegionArea)))
            error = "regioes";
    }
    if (error.empty() && (!rcBuildContours(&ctx, *chf, rc.maxSimplificationError, rc.maxEdgeLen, *contours) ||
                         !rcBuildPolyMesh(&ctx, *contours, rc.maxVertsPerPoly, *pm) ||
                         !rcBuildPolyMeshDetail(&ctx, *pm, *chf, rc.detailSampleDist, rc.detailSampleMaxError, *dm)))
        error = "poligonos";
    if (error.empty() && pm->npolys > 0) {
        for (int i = 0; i < pm->npolys; i++) pm->flags[i] = pm->areas[i] != RC_NULL_AREA ? OPEN : 0;
        dtNavMeshCreateParams p{};
        p.verts = pm->verts, p.vertCount = pm->nverts, p.polys = pm->polys, p.polyAreas = pm->areas;
        p.polyFlags = pm->flags, p.polyCount = pm->npolys, p.nvp = pm->nvp;
        p.detailMeshes = dm->meshes, p.detailVerts = dm->verts, p.detailVertsCount = dm->nverts;
        p.detailTris = dm->tris, p.detailTriCount = dm->ntris;
        p.walkableHeight = float(cfg.height), p.walkableRadius = float(cfg.radius), p.walkableClimb = float(cfg.step_height);
        p.tileX = tx, p.tileY = tz;
        rcVcopy(p.bmin, pm->bmin), rcVcopy(p.bmax, pm->bmax);
        p.cs = rc.cs, p.ch = rc.ch, p.buildBvTree = true;
        unsigned char* data = nullptr;
        int len = 0;
        if (!dtCreateNavMeshData(&p, &data, &len)) error = "montar o mapa";
        else out.data.assign(data, data + len), dtFree(data);
        out.polygons = pm->npolys;
    }
    rcFreeHeightField(hf), rcFreeCompactHeightfield(chf), rcFreeContourSet(contours);
    rcFreePolyMesh(pm), rcFreePolyMeshDetail(dm);
    return error;
}

