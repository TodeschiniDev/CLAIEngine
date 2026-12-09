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

