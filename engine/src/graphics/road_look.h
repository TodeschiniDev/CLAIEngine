// The look of the roads: the street surfaces (pedido REQ-01), from a folder (the game's <assets>/roads/).
// A file that is missing keeps that part in its plain color. Textures repeat in meters of the world:
// asphalt and dirt every 4 m (along the road), sidewalk blocks every 2 m, the curb's face every 1 m.
#pragma once
#include "meshes.h"
#include <string>

class Video;

struct RoadLook {
    int asphalt = -1, dirt = -1, walk = -1, curb = -1;  // from Video::upload_texture (-1 = plain color)
    int asphalt_n = -1, dirt_n = -1, walk_n = -1, curb_n = -1;  // their relief maps (<name>_N.png; -1 = flat)
    int asphalt_r = -1, dirt_r = -1, walk_r = -1, curb_r = -1;  // their shine maps (<name>_R.png; -1 = no shine)
    void add_maps(Mesh& m) const;  // the relief and shine maps that go with the mesh's texture (one of the four)
    std::string notes;                                  // what was not found (said once)
};

RoadLook load_road_look(Video& video, const std::string& folder);

constexpr double ASPHALT_METERS = 4, WALK_METERS = 2, CURB_METERS = 1, CURB_HEIGHT = 0.3;
