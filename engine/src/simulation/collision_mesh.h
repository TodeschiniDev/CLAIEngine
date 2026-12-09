// Collision shape of a still model, made once from the model (graphics side) and kept as a small text file in
// the game folder (game/collision/<archetype>.col, in git). The simulation reads only this file, never the art:
// same result on every machine, and the tests run without the owner's assets.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct CollisionMesh {
    std::vector<float> points;        // x, y, z (meters, around the model's pivot; the archetype scale not applied)
    std::vector<uint32_t> triangles;  // 3 point numbers each
};

// Text: a comment line, "points N", N lines "x y z", "triangles M", M lines "a b c".
std::string write_collision(const CollisionMesh& c, const std::string& comment);
// "" = read; otherwise what is wrong.
std::string read_collision(const std::string& text, CollisionMesh& out);
// Joins points closer than half a millimeter (the model repeats them per face) and drops flat triangles.
CollisionMesh weld(const std::vector<float>& points, const std::vector<uint32_t>& triangles);
