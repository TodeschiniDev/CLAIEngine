#include "road_look.h"
#include "image.h"
#include "video.h"
#include <filesystem>

RoadLook load_road_look(Video& video, const std::string& folder) {
    RoadLook l;
    auto load = [&](const char* name) {
        const std::string path = folder + "/" + name + ".png";
        if (folder.empty() || !std::filesystem::exists(path)) return -1;
        const Image img = read_png(path);
        if (img.rgba.empty()) return l.notes += "textura de rua ilegivel: " + path + "\n", -1;
        return video.upload_texture(img);
    };
    l.asphalt = load("T_Road_Asphalt_A"), l.dirt = load("T_Road_Dirt");
    l.walk = load("T_Sidewalk_Blocks"), l.curb = load("T_Curb");
    l.asphalt_n = load("T_Road_Asphalt_A_N"), l.dirt_n = load("T_Road_Dirt_N");
    l.walk_n = load("T_Sidewalk_Blocks_N"), l.curb_n = load("T_Curb_N");
    return l;
}
