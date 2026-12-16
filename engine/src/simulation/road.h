// Roads drawn in the editor: points the road passes through, joined by Bezier curves (handles automatic, or
// dragged by the owner). The ground follows the road: flat across it, along it the terrain smoothed with at
// most the climb each road allows, banks down to the natural ground. One text file per road in game/roads/ (people drawing
// different roads never touch the same file). Pure functions: the same result on every machine.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct TerrainConfig;
struct World;

struct RoadPoint {
    double x = 0, z = 0;
    bool manual = false;  // handle dragged by the owner (else made smooth from the neighbors)
    double hx = 0, hz = 0;  // handle: the curve leaves toward point + h and arrives from point - h
    bool operator==(const RoadPoint&) const = default;
};

struct Road {
    std::string name, kind = "street";  // street, highway, dirt
    double width = 8;
    bool closed = false;  // the last point joins the first (a loop; needs 3 points)
    double sidewalk = -1;  // width of the sidewalk on each side (meters); -1 = by kind (street 2, others none)
    double climb = -1;     // most climb along it (%); -1 = 8, as roads made before v0.9.76
    double bank = -1;      // how far its banks go per meter of height between road and ground; -1 = 1.5
    std::vector<RoadPoint> points;
    bool operator==(const Road&) const = default;
};

// A road ready for the terrain and the drawing: its middle line every meter, with the height of the road.
struct RoadShape {
    std::string name, kind;
    double half = 4;                    // half the width
    double walk = 0;                    // sidewalk width on each side (0 = none)
    double climb = 0.08, bank = 1.5;    // as Road, climb in meters per meter
    std::vector<double> x, z, y;        // the middle line
    std::vector<double> box;            // per group of samples: min x, min z, max x, max z (with the reach)
    bool closed = false;                // a loop: the last sample is the first
};

// Where roads meet (they cross, or one ends on another): found by itself, no file. Flat at one height, its
// own asphalt with rounded corners, drawn over the roads' strips.
struct RoadJunction {
    double x = 0, z = 0, y = 0;
    double reach = 0;                            // from the middle to where each arm's edge ends
    double radius = 0;                           // to the farthest point of the outline (flat inside)
    std::string kind;                            // of the widest road (its color)
    std::vector<std::pair<size_t, size_t>> on;   // (road in the network, its sample at the junction)
    std::vector<double> outline;                 // x, z around the asphalt, counterclockwise
    double bank = 1.5;                           // the mean of its roads'
    double walk = 0;                             // the widest sidewalk of its roads
    std::vector<std::vector<double>> curbs;      // x, z along the outline between the arms (where sidewalks go)
};

struct RoadNetwork {
    uint64_t version = 0;
    std::vector<RoadShape> roads;
    std::vector<RoadJunction> junctions;
    std::vector<float> walk;        // sidewalk triangles (road_walk.cpp): 9 numbers each (x, y, z of 3 corners)
    std::vector<float> walk_solid;  // the same for the physics: the curb as a short ramp
};

constexpr double ROAD_SHOULDER = 1.0;  // flat beside the road (meters)
constexpr double ROAD_BANK_HEIGHT = 8; // a bank grows with the height up to this many meters (times Road::bank: 12 m)
constexpr int ROAD_GROUP = 16;         // samples per box
constexpr double ROAD_CORNER = 3;      // radius of a junction's corners (meters)

// Handle of point i as the curve uses it (the dragged one, or the automatic one).
void road_handle(const Road& r, size_t i, double& hx, double& hz);
// The sidewalk width a road has (its own, or by kind).
double road_sidewalk(const Road& r);
// The most climb (%) and the bank a road has, and the climb a new road of a kind starts with.
double road_climb(const Road& r);
double road_bank(const Road& r);
double road_climb_of(const std::string& kind);
// How many curves the road has (a loop: one more, back to the first point), and the point at t (0 to 1) of one.
size_t road_pieces(const Road& r);
void road_piece_point(const Road& r, size_t piece, double t, double& x, double& z);
// The middle line of a road every meter (x, z); empty with fewer than two points.
// The piece of road (from point i to the next) passing closest to x, z, how far its curve passes, and where.
size_t road_piece_near(const Road& r, double x, double z, double& distance, double* near_x = nullptr, double* near_z = nullptr);
void road_middle(const Road& r, std::vector<double>& xs, std::vector<double>& zs);
// The roads ready for the terrain: each one on the ground as the earlier ones left it. 'base' is the terrain
// without roads (rules and sculpting). 'version' tells the drawing that something changed.
std::shared_ptr<const RoadNetwork> build_roads(const TerrainConfig& base, const std::vector<Road>& roads, uint64_t version);
// Ground height at x, z after the roads, from the height 'natural' had there without them. A junction or a
// road's flat part decides alone (another road's bank never lifts it); elsewhere the banks blend.
// firm (0 to 1): leveled for a building, the banks leave it as it is (but the 3 m beside a road still ease to it).
double road_ground(const RoadNetwork& n, double x, double z, double natural, double firm = 0);
// True when x, z is on a road or its shoulder (no trees or rocks there).
bool on_road(const RoadNetwork& n, double x, double z);
// Chunks (of side 'chunk') a road reaches; changes when any road there changes.
std::vector<std::pair<int, int>> road_chunks(const RoadNetwork* n, double chunk);
uint64_t road_stamp(const RoadNetwork* n, int cx, int cz, double chunk);

// File of a road (game/roads/<name>.road) and its text: "kind", "width", "climb", "bank", "closed" (a loop), then "point x z [hx hz]" lines.
std::string road_path(const std::string& name);
std::string write_road(const Road& r);
std::string read_road(const std::string& text, Road& out);  // "" = read; otherwise what is wrong

// The world's roads replaced by 'roads' (or made again after the ground under them changed): terrain, chunks
// near the old and the new roads made again.
void set_roads(World& w, const std::vector<Road>& roads);
