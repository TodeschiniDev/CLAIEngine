// Small text helpers shared by the editor's commands (edits.cpp, edits_roads.cpp).
#pragma once
#include "edits.h"
#include <cmath>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

inline EditResult fail(const std::string& why) {
    EditResult r;
    r.ok = false, r.message = "erro: " + why;
    return r;
}

// Up to 3 decimals, no trailing zeros ("0.35", "10", "-2.125").
inline std::string num(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", std::fabs(v) < 0.0005 ? 0.0 : v);
    std::string s = b;
    while (s.back() == '0') s.pop_back();
    if (s.back() == '.') s.pop_back();
    return s;
}

// Reads 'count' numbers (count < 0: all that are left). False if missing or not numbers.
inline bool numbers(std::istringstream& in, int count, std::vector<double>& out) {
    double v;
    while ((count < 0 || int(out.size()) < count) && in >> v) out.push_back(v);
    if (count < 0) return !out.empty() && in.eof();
    return int(out.size()) == count;
}

// What keeps where a ready-made building was placed, on three of its pieces (Placement::spot).
inline std::string spot_text(const std::string& building, const Placement& q, size_t i, size_t count) {
    if (i != 0 && i != count / 2 && i + 1 != count) return "";
    return num(q.x) + " " + num(q.y) + " " + num(q.z) + " " + num(q.yaw) + " " + building;
}

// Where a ready-made building stands, from pieces that came from it (edits_renew.cpp): x y z yaw; how many pieces agree.
int building_spot(const std::vector<const Placement*>& there, const std::vector<Placement>& ready, double at[4]);
bool same_piece(const Placement& a, const Placement& b);  // the same kind, place (within 2 cm, half a degree), paint and spot

inline void turn_about(double degrees, double cx, double cz, double& x, double& z) {  // the same way as a piece's yaw
    const double a = degrees * 3.14159265358979323846 / 180, c = std::cos(a), s = std::sin(a), dx = x - cx, dz = z - cz;
    x = cx + c * dx + s * dz, z = cz - s * dx + c * dz;
}
