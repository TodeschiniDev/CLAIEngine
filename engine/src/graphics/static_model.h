// A still model (.fbx) in parts, one per material: each part with its own texture (the color image the
// material points to, looked for next to the .fbx). For the modular kits, where one wall has brick, concrete
// and wood. Characters are in character_asset.h.
#pragma once
#include "collision_mesh.h"
#include "meshes.h"
#include <string>
#include <vector>

struct ModelPart {
    Mesh mesh;            // vertex colors: the material color when there is no texture, white otherwise
    std::string texture;  // full path of the color image ("" = none, or not found next to the .fbx)
};

// Error: exception that explains.
std::vector<ModelPart> load_fbx_parts(const std::string& path);

// All parts' triangles in one collision shape (repeated points joined).
CollisionMesh collision_of(const std::vector<ModelPart>& parts);
