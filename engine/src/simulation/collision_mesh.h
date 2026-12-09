// Collision shape of a still model, made once from the model (graphics side) and kept as a small text file in
// the game folder (game/collision/<archetype>.col, in git). The simulation reads only this file, never the art:
// same result on every machine, and the tests run without the owner's assets.
// Usually a few boxes (fit_boxes); the exact triangles only when asked (kit{ exact = true }).
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct CollisionMesh {
    std::vector<float> boxes;         // 6 per box: center x, y, z and half sides x, y, z (empty = triangles)
    std::vector<float> points;        // x, y, z (meters, around the model's pivot; the archetype scale not applied)
    std::vector<uint32_t> triangles;  // 3 point numbers each
};

// Text: a comment line, then "boxes N" and N lines "x y z hx hy hz", or "points N", N lines "x y z",
// "triangles M", M lines "a b c".
std::string write_collision(const CollisionMesh& c, const std::string& comment);
// "" = read; otherwise what is wrong.
std::string read_collision(const std::string& text, CollisionMesh& out);
// Joins points closer than half a millimeter (the model repeats them per face) and drops flat triangles.
CollisionMesh weld(const std::vector<float>& points, const std::vector<uint32_t>& triangles);
// A few boxes covering the triangles: the model in 5 cm cubes (filled inside), joined into big boxes; bits
// smaller than 20 cm (handles, screws), thin trims on a bigger box and sills under 10 cm left out, touching ones that fit
// together joined (never across a gap); coarser cubes while more than 'most' boxes come out.
CollisionMesh fit_boxes(const CollisionMesh& triangles, int most = 16);
// Goes up when fit_boxes changes: files made by an older rule are made again when the editor turns on.
constexpr int BOX_RULE = 2;
