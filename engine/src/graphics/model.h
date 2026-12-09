#pragma once
#include "meshes.h"
#include "video.h"
#include "world.h"
#include <array>
#include <map>
#include <string>

// Model file (.glb, glTF 2.0; .fbx files go through load_fbx_static) as one mesh: all its parts with their node transforms, colors from the
// material base color (or COLOR_0). Textures are not read yet. Error: exception that explains.
Mesh load_glb(const std::string& path);

// Final art for the archetypes (archetype{} of the level), loaded from the owner's assets folder on first
// use. Missing or broken file: the archetype keeps its blockout shape (and the reason is noted once).
class ModelCache {
public:
    explicit ModelCache(std::string assets_folder) : folder(std::move(assets_folder)) {}
    // GPU mesh of the archetype's model, or -1 to draw the blockout instead.
    int mesh_for(Video& video, const World& w, const std::string& archetype);
    // Half sides of the archetype's model with its scale (loads it if needed). False: no usable model.
    bool half_size(Video& video, const World& w, const std::string& archetype, float half[3]);
    std::string notes;  // why models were not used (shown once)

private:
    std::string folder;
    std::map<std::string, int> loaded;  // visual file -> mesh (-1 = not usable)
    std::map<std::string, std::array<float, 3>> sizes;  // visual file -> half sides of the model
};

// Folder of the owner's assets: CLAI_ASSETS if set, otherwise <game folder>/../assets.
std::string assets_folder(const std::string& game_folder);
