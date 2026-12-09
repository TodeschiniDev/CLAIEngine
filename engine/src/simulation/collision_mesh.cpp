#include "collision_mesh.h"
#include <cmath>
#include <cstdio>
#include <map>
#include <sstream>
#include <tuple>

std::string write_collision(const CollisionMesh& c, const std::string& comment) {
    std::string s = "-- " + comment + "\npoints " + std::to_string(c.points.size() / 3) + "\n";
    char b[96];
    for (size_t i = 0; i + 2 < c.points.size(); i += 3) {
        std::snprintf(b, sizeof b, "%.4f %.4f %.4f\n", c.points[i], c.points[i + 1], c.points[i + 2]);
        s += b;
    }
    s += "triangles " + std::to_string(c.triangles.size() / 3) + "\n";
    for (size_t i = 0; i + 2 < c.triangles.size(); i += 3)
        s += std::to_string(c.triangles[i]) + " " + std::to_string(c.triangles[i + 1]) + " " + std::to_string(c.triangles[i + 2]) + "\n";
    return s;
}

std::string read_collision(const std::string& text, CollisionMesh& out) {
    std::istringstream in(text);
    std::string line, word;
    std::getline(in, line);  // comment
    size_t n = 0, m = 0;
    if (!(in >> word >> n) || word != "points") return "falta 'points N'";
    out.points.resize(n * 3);
    for (float& v : out.points) {
        double d;
        if (!(in >> d)) return "pontos incompletos";
        v = float(d);
    }
    if (!(in >> word >> m) || word != "triangles") return "falta 'triangles M'";
    out.triangles.resize(m * 3);
    for (uint32_t& t : out.triangles)
        if (!(in >> t) || t >= n) return "triangulo com ponto que nao existe";
    return "";
}

CollisionMesh weld(const std::vector<float>& points, const std::vector<uint32_t>& triangles) {
    CollisionMesh c;
    std::map<std::tuple<long, long, long>, uint32_t> seen;  // position in half millimeters -> point
    std::vector<uint32_t> to(points.size() / 3);
    for (size_t i = 0; i < to.size(); i++) {
        const auto key = std::make_tuple(std::lround(points[i * 3] * 2000.0), std::lround(points[i * 3 + 1] * 2000.0),
                                         std::lround(points[i * 3 + 2] * 2000.0));
        auto it = seen.find(key);
        if (it == seen.end()) {
            it = seen.emplace(key, uint32_t(c.points.size() / 3)).first;
            c.points.insert(c.points.end(), {points[i * 3], points[i * 3 + 1], points[i * 3 + 2]});
        }
        to[i] = it->second;
    }
    for (size_t i = 0; i + 2 < triangles.size(); i += 3) {
        const uint32_t a = to[triangles[i]], b = to[triangles[i + 1]], d = to[triangles[i + 2]];
        if (a != b && b != d && a != d) c.triangles.insert(c.triangles.end(), {a, b, d});
    }
    return c;
}
