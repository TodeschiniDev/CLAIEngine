// A fence's points and gaps: reading them, the stretch near a spot, gaps kept when the points change (fence.h).
#include "fence.h"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace {

const FencePoint& start_of(const Fence& f, int i) { return f.points[size_t(i)]; }
const FencePoint& end_of(const Fence& f, int i) { return f.points[size_t(i + 1) % f.points.size()]; }

}  // namespace

int fence_near(const Fence& f, double x, double z, double& along, double& away) {
    int best = -1;
    for (int i = 0; i < fence_stretches(f); i++) {
        const FencePoint &a = start_of(f, i), &b = end_of(f, i);
        const double dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
        const double t = l2 > 0 ? std::clamp(((x - a.x) * dx + (z - a.z) * dz) / l2, 0.0, 1.0) : 0;
        const double ex = a.x + dx * t - x, ez = a.z + dz * t - z, d = std::sqrt(ex * ex + ez * ez);
        if (best < 0 || d < away) best = i, along = t, away = d;
    }
    return best;
}

void keep_gaps(const Fence& before, Fence& next) {
    next.gaps.clear();
    for (FenceGap g : before.gaps) {
        const FencePoint &a = start_of(before, g.stretch), &b = end_of(before, g.stretch);
        double along = 0, away = 0;
        const int i = fence_near(next, a.x + (b.x - a.x) * g.along, a.z + (b.z - a.z) * g.along, along, away);
        if (i >= 0) g.stretch = i, g.along = along, next.gaps.push_back(g);
    }
}

std::string read_fence(const std::string& points, const std::string& gaps, const std::string& gates, Fence& f) {
    if (!fence_kind(f.kind)) return "kind e wall, wood ou wire";
    if (f.height < 0.3 || f.height > (f.kind == "cable" ? 14 : 8)) return "height vai de 0.3 a 8 (cabo: 14)";
    std::istringstream a(points), b(gaps);
    for (FencePoint p; a >> p.x >> p.z;) f.points.push_back(p);
    for (FenceGap g; b >> g.stretch >> g.along >> g.width;) {
        if (g.stretch < 0 || g.stretch >= fence_stretches(f) || g.along < 0 || g.along > 1 || g.width <= 0) return "gaps: trecho, parte (0 a 1) e largura";
        f.gaps.push_back(g);
    }
    std::istringstream c(gates);
    for (int i; c >> i;) {
        if (i < 0 || i >= int(f.gaps.size())) return "gates = \"0 2\": numeros de vaos que existem";
        f.gaps[size_t(i)].gate = true;
    }
    if (f.points.empty() || !a.eof() || !b.eof()) return "points = \"x z x z ...\", gaps = \"trecho parte largura ...\"";
    return "";
}
