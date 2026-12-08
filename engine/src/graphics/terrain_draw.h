#pragma once
#include "scene.h"
#include <future>
#include <map>
#include <utility>

// Terrain on screen: one mesh per loaded chunk (made from the same heights as the physics), uploaded
// when the chunk appears and freed when it goes; the sea is a flat sheet at height 0. Only reads the world.
class TerrainMeshes {
public:
    // Brings the GPU meshes in line with the chunks loaded now: starts building the new ones in parallel,
    // uploads the ready ones (a few per frame) and frees the ones that went away. Returns how many it uploaded.
    // wait = true: builds everything now (photos and tests need the whole picture at once).
    int sync(Video& video, const World& m, bool wait = false);
    // Adds the ground, the sea and the props (trees, rocks) to the scene.
    // tree_model / rock_model: mesh of the archetype's model (-1 = blockout).
    void add_to_scene(const World& m, const SceneMeshes& meshes, std::vector<DrawItem>& scene, int tree_model = -1,
                      int rock_model = -1) const;
    size_t loaded() const { return chunk_mesh.size(); }
    void reset(Video& video);  // frees everything (new match: the terrain may have changed)

private:
    std::map<std::pair<int, int>, int> chunk_mesh;
    // Meshes being built in parallel (another thread), uploaded when ready: the frame never waits for them.
    std::map<std::pair<int, int>, std::future<Mesh>> building;
    int sea = -1;
};

// Mesh of one chunk from its heights (positions relative to the chunk corner).
Mesh chunk_mesh_from(const TerrainConfig& c, int cx, int cz);
