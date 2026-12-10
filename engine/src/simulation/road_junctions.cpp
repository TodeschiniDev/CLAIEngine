// Where roads meet: found from the middle lines, then shaped (the asphalt between the arms, rounded corners).
#include "road_junctions.h"
#include <algorithm>
#include <cmath>

namespace {

// Closest sample of a road's middle line to x, z (and the point on the line there).
double nearest(const RoadShape& s, double x, double z, size_t& sample, double& px, double& pz) {
    double best = 1e30;
    for (size_t k = 0; k + 1 < s.x.size(); k++) {
        const double ax = s.x[k], az = s.z[k], dx = s.x[k + 1] - ax, dz = s.z[k + 1] - az, len2 = dx * dx + dz * dz;
        const double t = len2 > 0 ? std::clamp(((x - ax) * dx + (z - az) * dz) / len2, 0.0, 1.0) : 0;
        const double qx = ax + dx * t, qz = az + dz * t, d = std::hypot(qx - x, qz - z);
        if (d < best) best = d, sample = t < 0.5 ? k : k + 1, px = qx, pz = qz;
    }
    return best;
}

void add(std::vector<RoadJunction>& found, const std::vector<RoadShape>& shapes, double x, double z, size_t ra, size_t ka, size_t rb, size_t kb) {
    const double merge = shapes[ra].half + shapes[rb].half;
    for (RoadJunction& j : found)
        if (std::hypot(j.x - x, j.z - z) < merge) {
            for (auto [r, k] : {std::pair{ra, ka}, std::pair{rb, kb}})
                if (std::none_of(j.on.begin(), j.on.end(), [&](auto& o) { return o.first == r; })) j.on.push_back({r, k});
            return;
        }
    RoadJunction j;
    j.x = x, j.z = z, j.on = {{ra, ka}, {rb, kb}};
    found.push_back(j);
}

// Boxes of ROAD_GROUP samples (no reach), to skip far pieces quickly.
std::vector<double> boxes(const RoadShape& s) {
    std::vector<double> out;
    for (size_t from = 0; from + 1 < s.x.size(); from += ROAD_GROUP) {
        double b[4] = {1e30, 1e30, -1e30, -1e30};
        for (size_t k = from; k <= std::min(from + ROAD_GROUP, s.x.size() - 1); k++)
            b[0] = std::min(b[0], s.x[k]), b[1] = std::min(b[1], s.z[k]), b[2] = std::max(b[2], s.x[k]), b[3] = std::max(b[3], s.z[k]);
        out.insert(out.end(), b, b + 4);
    }
    return out;
}

}  // namespace

std::vector<RoadJunction> find_junctions(const std::vector<RoadShape>& shapes) {
    std::vector<RoadJunction> found;
    std::vector<std::vector<double>> box(shapes.size());
    for (size_t i = 0; i < shapes.size(); i++) box[i] = boxes(shapes[i]);
    for (size_t a = 0; a < shapes.size(); a++)
        for (size_t b = a + 1; b < shapes.size(); b++) {
            const RoadShape &A = shapes[a], &B = shapes[b];
            if (A.x.size() < 2 || B.x.size() < 2) continue;
            for (size_t ga = 0; ga * 4 < box[a].size(); ga++)  // crossings
                for (size_t gb = 0; gb * 4 < box[b].size(); gb++) {
                    const double *p = &box[a][ga * 4], *q = &box[b][gb * 4];
                    if (p[0] > q[2] || q[0] > p[2] || p[1] > q[3] || q[1] > p[3]) continue;
                    for (size_t i = ga * ROAD_GROUP; i < std::min((ga + 1) * ROAD_GROUP, A.x.size() - 1); i++)
                        for (size_t k = gb * ROAD_GROUP; k < std::min((gb + 1) * ROAD_GROUP, B.x.size() - 1); k++) {
                            const double rx = A.x[i + 1] - A.x[i], rz = A.z[i + 1] - A.z[i], sx = B.x[k + 1] - B.x[k], sz = B.z[k + 1] - B.z[k];
                            const double den = rx * sz - rz * sx;
                            if (std::fabs(den) < 1e-9) continue;
                            const double wx = B.x[k] - A.x[i], wz = B.z[k] - A.z[i];
                            const double t = (wx * sz - wz * sx) / den, u = (wx * rz - wz * rx) / den;
                            if (t < 0 || t >= 1 || u < 0 || u >= 1) continue;
                            add(found, shapes, A.x[i] + rx * t, A.z[i] + rz * t, a, t < 0.5 ? i : i + 1, b, u < 0.5 ? k : k + 1);
                        }
                }
            for (int side = 0; side < 2; side++)  // an end of one on the other
                for (auto [from, to] : {std::pair{a, b}, std::pair{b, a}}) {
                    const RoadShape &F = shapes[from], &T = shapes[to];
                    if (F.closed) continue;  // a loop has no ends
                    const size_t end = side ? F.x.size() - 1 : 0;
                    size_t k = 0;
                    double px = 0, pz = 0;
                    if (nearest(T, F.x[end], F.z[end], k, px, pz) < T.half + F.half + 1) add(found, shapes, px, pz, from, end, to, k);
                }
        }
    return found;
}

void reach_junctions(std::vector<RoadShape>& shapes, std::vector<RoadJunction>& junctions) {
    for (RoadJunction& j : junctions)
        for (auto& [r, k] : j.on) {
            RoadShape& s = shapes[r];
            if (s.closed || (k != 0 && k + 1 != s.x.size()) || std::hypot(s.x[k] - j.x, s.z[k] - j.z) < 0.5) continue;
            if (k + 1 == s.x.size()) {
                s.x.push_back(j.x), s.z.push_back(j.z), k = s.x.size() - 1;
                continue;
            }
            s.x.insert(s.x.begin(), j.x), s.z.insert(s.z.begin(), j.z);
            for (RoadJunction& other : junctions)  // the samples of this road moved one up
                for (auto& [r2, k2] : other.on)
                    if (r2 == r && &k2 != &k) k2++;
        }
}

void shape_junction(RoadJunction& j, const std::vector<RoadShape>& shapes) {
    double widest = 0;
    for (auto [r, k] : j.on)
        if (shapes[r].half > widest) widest = shapes[r].half, j.kind = shapes[r].kind;
    j.reach = widest + ROAD_CORNER;
    struct Arm {
        double angle, ux, uz, half, px, pz;  // outward along the road at its end cap, which is at px, pz
        size_t road;
        long at, sign;  // the cap's sample and which way the road leaves
    };
    std::vector<Arm> arms;
    auto sample = [&](const RoadShape& s, long i) {  // a loop goes around; an open road stops at its ends
        const long last = long(s.x.size()) - 1;
        return size_t(s.closed ? ((i % last) + last) % last : std::clamp(i, 0L, last));
    };
    for (auto [r, k] : j.on) {  // each road leaves the junction one way or both
        const RoadShape& s = shapes[r];
        const long step = long(std::ceil(j.reach));
        for (long sign = -1; sign <= 1; sign += 2) {
            const size_t far = sample(s, long(k) + sign * step), back = sample(s, long(k) + sign * (step - 1));
            if (std::hypot(s.x[far] - j.x, s.z[far] - j.z) < j.reach * 0.5) continue;  // the road ends here
            // The direction at the cap as the road's own sidewalk takes it (the samples on both sides): on a curve
            // a one-sided direction leaves a wedge between the road's sidewalk and the junction's.
            const size_t ahead = sample(s, long(k) + sign * (step + 1));
            const double dx = s.x[ahead] - s.x[back], dz = s.z[ahead] - s.z[back], len = std::hypot(dx, dz);
            if (len < 1e-9) continue;
            arms.push_back({std::atan2(s.z[far] - j.z, s.x[far] - j.x), dx / len, dz / len, s.half, s.x[far], s.z[far], r, long(k) + sign * step, sign});
        }
    }
    std::sort(arms.begin(), arms.end(), [](const Arm& a, const Arm& b) { return a.angle < b.angle; });
    j.outline.clear(), j.curbs.clear(), j.radius = j.reach;
    if (arms.size() < 2) return;
    for (size_t i = 0; i < arms.size(); i++) {
        const Arm &a = arms[i], &b = arms[(i + 1) % arms.size()];
        const double rx = a.px + a.uz * a.half, rz = a.pz - a.ux * a.half;  // right edge end (the cap is square to the road)
        const double lx = a.px - a.uz * a.half, lz = a.pz + a.ux * a.half;  // left
        const double nx = b.px + b.uz * b.half, nz = b.pz - b.ux * b.half;  // next right
        j.outline.insert(j.outline.end(), {rx, rz, lx, lz});
        const size_t mark = j.outline.size() - 2;  // the curb: from this arm's left edge to the next one's right
        if (a.road == b.road && a.sign == -b.sign) {  // both ways of one road side by side: its own edge (a curve stays a curve)
            const RoadShape& s = shapes[a.road];
            for (long q = a.at - a.sign; q != b.at; q -= a.sign) {
                const size_t m = sample(s, q), m0 = sample(s, q - 1), m1 = sample(s, q + 1);
                const double tx = s.x[m1] - s.x[m0], tz = s.z[m1] - s.z[m0], tl = std::hypot(tx, tz);
                if (tl > 1e-9) j.outline.insert(j.outline.end(), {s.x[m] - a.sign * tz / tl * s.half, s.z[m] + a.sign * tx / tl * s.half});
            }
        } else {
            // The corner: from this left edge to the next right edge, rounded toward where the two edges meet.
            const double den = a.ux * b.uz - a.uz * b.ux;
            double cx = (lx + nx) / 2, cz = (lz + nz) / 2;
            if (std::fabs(den) > 1e-3) {
                const double t = ((nx - lx) * b.uz - (nz - lz) * b.ux) / den, u = ((nx - lx) * a.uz - (nz - lz) * a.ux) / den;
                if (t < 0 && u < 0) cx = lx + a.ux * t, cz = lz + a.uz * t;
            }
            for (int s = 1; s < 6; s++) {
                const double t = s / 6.0, v = 1 - t;
                j.outline.insert(j.outline.end(), {v * v * lx + 2 * v * t * cx + t * t * nx, v * v * lz + 2 * v * t * cz + t * t * nz});
            }
        }
        std::vector<double>& curb = j.curbs.emplace_back(j.outline.begin() + long(mark), j.outline.end());
        curb.insert(curb.end(), {nx, nz});
    }
    for (size_t i = 0; i + 1 < j.outline.size(); i += 2) j.radius = std::max(j.radius, std::hypot(j.outline[i] - j.x, j.outline[i + 1] - j.z));
}
