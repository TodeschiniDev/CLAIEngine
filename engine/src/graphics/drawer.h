#pragma once
#include "model.h"
#include "terrain_draw.h"

// Everything drawn in a frame: the objects (blockout or the archetype's model), the terrain chunks loaded
// now and their props. Used by the window, the photos and the tests. Presentation only.
class Drawer {
public:
    Drawer(Video& video, const std::string& assets);
    std::vector<DrawItem> scene(Video& video, const World& w);
    void reset(Video& video);  // new match: the terrain may have changed
    TerrainMeshes terrain;
    ModelCache models;
    SceneMeshes meshes;
};
