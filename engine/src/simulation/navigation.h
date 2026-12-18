#pragma once
#include "physics.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// Paths for self-moving objects (Recast & Detour). Only door to them: nothing outside navigation.cpp
// includes their headers. Built at level load end (and by the editor) from static geometry. A map wider than ~190 m is made of
// 128 m pieces, built side by side; building again remakes only the pieces whose triangles or gates changed.
struct NavConfig {
    bool enabled = false;
    double radius = 0.4;     // largura de quem anda (distancia minima das paredes)
    double height = 1.0;   // altura minima livre
    double step_height = 0.5;   // maior degrau que sobe
    double slope = 45;   // steepest ground, degrees (steep{} changes it)
    double size = 30;   // the map covers x - size to x + size and z - size to z + size
    double x = 0, z = 0;  // the middle of the map
    double fit = 0;      // > 0: the map also covers every building, wall and patrol, this many meters around them, up to 160 m (world.cpp)
    double cell = 0.2;   // mesh detail (smaller = more precise, slower to build)
};

// A part of the ground that can be shut (a gate): four corners in order, and the heights it counts between.
struct NavZone {
    double x[4], z[4], low = 0, high = 0;
};

class Navigation {
public:
    Navigation();
    ~Navigation();
    Navigation(const Navigation&) = delete;
    Navigation& operator=(const Navigation&) = delete;

    // Makes the map from triangles (x, y, z per point; 3 point numbers per triangle). "" = done, else why not.
    std::string build(const std::vector<float>& v, const std::vector<int>& t, const NavConfig& cfg,
                      const std::vector<NavZone>& zones = {});
    void shut(int zone, bool shut);  // no path goes through it while shut (all open when built)
    bool ready() const;
    // Turning points from start to end (the first is the start itself). Empty: no path.
    // gates: also through what is shut (who can open it).
    std::vector<Vector3> path(Vector3 from, Vector3 to, bool gates = false) const;
    uint64_t fingerprint() const;  // sums up the mesh bytes (Windows and Linux must match)
    int polygons() const;
    int rebuilt() const;  // pieces made by the last build (the others were kept)

private:
    struct Impl;
    std::unique_ptr<Impl> d;
    std::vector<struct Piece> pieces_;
    int rebuilt_ = 0;
};
