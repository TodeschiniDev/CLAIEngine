#pragma once
#include "road_look.h"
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
    // tree_model / rock_model: meshes of the archetype's model (empty = blockout).
    void add_to_scene(const World& m, const SceneMeshes& meshes, std::vector<DrawItem>& scene, const std::vector<int>& tree_model = {},
                      const std::vector<int>& rock_model = {}) const;
    size_t loaded() const { return chunk_mesh.size(); }
    // New match: frees everything only if the terrain changed shape. Same terrain (e.g. the editor moved an
    // object): keeps the meshes, so the scenery does not vanish and come back.
    void reset(Video& video, const TerrainConfig& next);
    std::string roads_folder;  // the roads' textures (the game's <assets>/roads)
    std::string notes;   // things to tell the owner once (a texture that could not be read)
    // The editor: the ground is also drawn around what the camera looks at (as far as the game loads it around
    // the player), with its trees and rocks; only drawn, the physics stays around the player.
    bool around = false;
    bool contours = false;  // height lines over the ground and the roads
    double around_x = 0, around_z = 0;

private:
    RoadLook look;
    bool look_loaded = false;
    std::map<std::pair<int, int>, int> chunk_mesh;
    std::map<std::pair<int, int>, std::vector<PropPlan>> plans;  // the trees and rocks of each drawn chunk
    std::map<std::pair<int, int>, uint64_t> stamp;  // the sculpting and roads each mesh was made with
    uint64_t roads_built = 0;                       // the roads' version the meshes below were made from
    // The roads cut in pieces, one per terrain chunk: a piece is drawn only while its chunk is (no road
    // floating where the ground is not loaded yet).
    std::vector<std::pair<std::pair<int, int>, int>> road_mesh;
    void upload_road(Video& video, const Mesh& whole, double chunk);
    // Meshes being built in parallel (another thread), uploaded when ready: the frame never waits for them.
    std::map<std::pair<int, int>, std::future<Mesh>> building;
    int sea = -1;
    TerrainConfig built_for;  // the terrain the meshes above were made from
};

// Mesh of one chunk from its heights (positions relative to the chunk corner).
Mesh chunk_mesh_from(const TerrainConfig& c, int cx, int cz);
// Mesh of one road (in the world): a strip as wide as the road, a few centimeters over the ground (as the
// terrain 'ground', roads included, has it). texture >= 0: white vertices, the texture along the road.
Mesh road_mesh_from(const RoadShape& r, const TerrainConfig& ground, int texture = -1);
// Mesh of a junction: its outline filled, a few centimeters over the roads' strips.
Mesh junction_mesh_from(const RoadJunction& j, const TerrainConfig& ground, int texture = -1);
// A mesh cut by chunk (each triangle goes where its middle is).
std::map<std::pair<int, int>, Mesh> split_by_chunk(const Mesh& whole, double chunk);
// The sidewalks of the whole network: their tops (tops = true) or the curbs' faces (false).
Mesh walk_mesh_from(const RoadNetwork& n, bool tops = true, int texture = -1);
