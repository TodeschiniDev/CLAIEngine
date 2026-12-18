// Pieces of the map of paths (navigation.cpp only): a big map is built as 128 m squares, side by side.
#pragma once
#include "navigation.h"
#include "Recast.h"
#include <cstdint>
#include <string>
#include <vector>

constexpr double PIECE = 128;  // m: side of one piece of a big map (a small one is one piece, as before 18/12/2026)
constexpr unsigned short OPEN = 1, SHUT = 2;  // a polygon's flag
constexpr size_t MAX_ZONES = 62;  // area numbers below the plain walkable one (63)

// One piece of the map: what went into it (hash) and its bytes as built (Detour changes the copy it is given).
struct Piece {
    uint64_t input = 0;
    std::vector<unsigned char> data;
    int polygons = 0;
};

struct Grid {
    rcConfig rc{};       // the settings shared by every piece
    float orig[3]{};     // corner of the whole map
    int nx = 1, nz = 1;  // pieces
    int tile = 0;        // cells per piece side (0: one piece, no border)
    double side = 0;     // meters per piece side
};

Grid make_grid(const NavConfig& cfg, double low, double top);
// The settings of piece (tx, tz): its box grown by the border (what is near its edge counts).
rcConfig piece_config(const Grid& g, int tx, int tz);
// Builds one piece from the triangles that touch it. "" = done (data may stay empty: nothing to walk there).
std::string build_piece(const rcConfig& rc, int tx, int tz, const std::vector<float>& v, const std::vector<int>& tris,
                        const std::vector<NavZone>& zones, const NavConfig& cfg, Piece& out);
