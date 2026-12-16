// The owner's sculpting over the generated ground: height differences (centimeters, whole numbers: the same on
// every machine) on the same points as the chunks' height samples. Kept per tile (a chunk's points without its
// far row and column, which belong to the neighbor), one text file each in game/terrain/: people working on
// different areas never touch the same file. terrain_height and chunk_heights add it to the rules.
#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct TerrainConfig;

struct TerrainTile {
    uint32_t version = 0;            // changes on every edit (the drawing remakes chunks whose tiles changed)
    std::vector<int16_t> cm;         // points x points, row by row (z)
    std::vector<uint8_t> firm;       // same points, 0 to 100: how much the banks of the roads leave it alone (under a building); empty = none
    std::vector<uint8_t> bare;       // same points, 1 = no tree or rock of the rules there; empty = none
};

using TileKey = std::pair<int, int>;
using TerrainTiles = std::map<TileKey, std::shared_ptr<const TerrainTile>>;

struct TerrainLayer {
    int points = 63;  // per tile side: the chunk's samples - 1
    TerrainTiles tiles;
};

// Difference (meters) at a sample point (gx, gz count points from x = z = 0).
double layer_point(const TerrainLayer& l, int64_t gx, int64_t gz);
// Difference (meters) anywhere, blended between the 4 points around (step: meters between points).
double layer_height(const TerrainLayer& l, double step, double x, double z);
// How firm the ground is (0 to 1) at a sample point, and anywhere.
double firm_point(const TerrainLayer& l, int64_t gx, int64_t gz);
double firm_height(const TerrainLayer& l, double step, double x, double z);
// No tree or rock at the sample point nearest to x, z.
bool bare_at(const TerrainLayer& l, double step, double x, double z);
// Number that changes when any tile the chunk uses changes (its own and the 3 after it).
uint64_t layer_stamp(const TerrainLayer* l, int cx, int cz);

// File of a tile ("terrain/3_-2.ter", inside the game folder) and its text.
std::string tile_path(TileKey k);
std::string write_tile(const TerrainTile& t, int points);
// "" = read; otherwise what is wrong.
std::string read_tile(const std::string& text, int points, TerrainTile& out);
// Tile of a file name ("3_-2.ter"); false = not a tile file.
bool tile_of(const std::string& file_name, TileKey& out);

// One brush dab on the points within 'radius' of x, z: raise / lower (amount = meters at the middle),
// clear / grow (no trees and rocks of the rules there, or again), smooth (toward the neighbors' average) or flatten (toward 'level'; amount 0 to 1 = how much per dab). The
// touched tiles are replaced by new copies (new version from 'version'); all-zero tiles are dropped. 'rules'
// is the terrain without the layer and without the roads (for smooth and flatten); smooth also lets go of firm ground. Returns the chunks whose ground changed; "" in
// 'problem' = done.
std::vector<TileKey> sculpt(TerrainTiles& tiles, const TerrainConfig& rules, const std::string& mode, double x, double z,
                            double radius, double amount, double level, uint32_t& version, std::string& problem);
// Flat ground at 'level' under these rectangles (yaw in radians, turned as placed pieces) and 'margin' around
// them (and no trees or rocks), going back to what it was over 'blend' more meters (1.5 x the difference, up to 12, when that is more: no
// walls of earth). It becomes firm: the banks of the roads do not move it. Returns the chunks whose ground changed.
struct GroundBox {
    double x, z, yaw, half_x, half_z;
};
std::vector<TileKey> level_ground(TerrainTiles& tiles, const TerrainConfig& rules, const std::vector<GroundBox>& boxes, double level,
                                  double margin, double blend, uint32_t& version);
// Chunks whose ground differs between two sets of tiles (for undo and redo).
std::vector<TileKey> changed_chunks(const TerrainTiles& a, const TerrainTiles& b);
