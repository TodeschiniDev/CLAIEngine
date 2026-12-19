#pragma once
#include "meshes.h"
#include "video.h"
#include "world.h"
#include <array>
#include <map>
#include <vector>
#include <string>

// Model file (.glb, glTF 2.0; .fbx files go through load_fbx_static) as one mesh: all its parts with their node transforms, colors from the
// material base color (or COLOR_0). Textures are not read yet. Error: exception that explains.
Mesh load_glb(const std::string& path);

// Final art for the archetypes (archetype{} of the level), loaded from the owner's assets folder on first
// use. Missing or broken file: the archetype keeps its blockout shape (and the reason is noted once).
class ModelCache {
public:
    explicit ModelCache(std::string assets_folder) : folder(std::move(assets_folder)) {}
    // GPU meshes of the archetype's model, one per material (each with its texture); empty = draw the
    // blockout instead.
    const std::vector<int>& parts_for(Video& video, const World& w, const std::string& archetype);
    // The cube of a block with a texture (Archetype::texture, no model): -1 = it has none, or it cannot be read.
    int block_for(Video& video, const World& w, const std::string& archetype);
    const std::vector<int>& parts_of(Video& video, const Archetype& a);  // the same, for an archetype not in the world
    // Makes the collision file of a kit piece (game/collision/<archetype>.col) from its model, when missing.
    // Done on the owner's machine while editing; the file goes to git and the simulation reads only it.
    // Made again when the file is missing or was made by the editor from another model or rule (or 'again');
    // a file written by hand is never replaced. note: "" or what went wrong (the piece then collides as its box).
    struct Baked {
        bool made = false;
        std::string note;
    };
    Baked bake_collision(World& w, const std::string& archetype, bool again = false) const;
    // bake_collision for each kit piece (once each); when any file was made, the placed pieces are rebuilt
    // with it (the copy in memory forgotten). Returns what went wrong ("" = fine); 'made' says if any was made.
    std::string refresh_collisions(World& w, const std::vector<std::string>& archetypes, bool again, bool& made) const;
    // Half sides of the archetype's model with its scale (loads it if needed). False: no usable model.
    bool half_size(Video& video, const World& w, const std::string& archetype, float half[3]);
    // Middle and half sides of the model's box (from its pivot, with its scale), for pictures of it alone.
    bool box_of(Video& video, const Archetype& a, float middle[3], float half[3]);
    std::string notes;  // why models were not used (shown once)
    // How a model mesh shines by itself: 0 not, 1 a light (material "Light...": more as it gets dark), 2 a screen ("Screen...").
    int shine(int mesh) const {
        auto it = shines.find(mesh);
        return it == shines.end() ? 0 : it->second;
    }

private:
    std::string folder;
    std::map<std::string, std::vector<int>> loaded;  // visual file -> meshes (empty = not usable)
    std::map<std::string, int> textures;                // image file -> texture (shared by the models)
    std::map<std::string, int> blocks;                  // archetype -> block_for()
    std::map<int, int> shines;                          // mesh -> shine()
    int texture_for(Video& video, const std::string& image);
    std::map<std::string, std::array<float, 3>> sizes;  // visual file -> half sides of the model
    std::map<std::string, std::array<float, 3>> middles;  // visual file -> middle of its box
};

// Folder of the owner's assets: CLAI_ASSETS if set, otherwise <game folder>/../assets.
std::string assets_folder(const std::string& game_folder);
