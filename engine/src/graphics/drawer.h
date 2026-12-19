#pragma once
#include "model.h"
#include "grass.h"
#include "puppets.h"
#include "terrain_draw.h"

// Smooth motion: the simulation moves 60 times per second, the screen may draw more often. Each moving
// object is drawn between where it was before the last step and where it is now ('alpha' = how far into
// the next step the clock is). Only the drawing changes; the simulation does not.
struct Smoothing {
    std::map<uint32_t, Vector3> before;  // body -> position before the last step
    double alpha = 1;
    void remember(const World& w);  // call right before each step
    Vector3 position(const World& w, const Object& o) const;
};

// The engine's shaders (scene, overlay, characters), from the build's shader folder: before any drawing.
void load_engine_shaders(Video& video);

// Everything drawn in a frame: the objects (blockout or the archetype's model), the terrain chunks loaded
// now and their props; animated characters go to 'puppets.characters'. Used by the window, the photos and
// the tests. Presentation only.
class Drawer {
public:
    Drawer(Video& video, const std::string& assets);
    std::vector<DrawItem> scene(Video& video, const World& w, const Smoothing* smooth = nullptr);
    void reset(Video& video, const World& next);  // new match (keeps the terrain meshes if the terrain is the same)
    bool wait_for_terrain = false;  // photos and tests: whole terrain at once (the window builds it in parallel)
    std::vector<uint32_t> cut;      // bodies drawn with the opening of View::cut
    std::string ghost;              // the object drawn see-through (View::solid); empty: none
    TerrainMeshes terrain;
    ModelCache models;
    Puppets puppets;
    Grass grass;
    SceneMeshes meshes;
};
