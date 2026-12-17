// Claude's eyes on buildings (owner, 17/12/2026: fewer badly framed photos): a floor plan from above with what is above a
// cut hidden, and a room seen from inside in six directions. With frames (look.cpp) behind photo_command (camera_rig.h).
#include "camera_rig.h"
#include "scene.h"
#include "terrain.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <set>
#include <sstream>

namespace {

constexpr int W = 640, H = 480;

std::string save(const Image& img, const std::string& dir, const std::string& file) {
    std::filesystem::create_directories(dir);
    const std::string path = dir + "/" + file + ".png";
    return save_png(path, img) ? path : "";
}

// "plan <file> <cut m above the building's floor> <group>": straight down, north up, east right.
std::string plan(Game& j, Drawer& drawer, Video& v, std::istringstream& in, const std::string& dir) {
    std::string file, group;
    double cut = 0;
    in >> file >> cut;
    std::getline(in >> std::ws, group);
    double lo[3] = {1e9, 1e9, 1e9}, hi[3] = {-1e9, -1e9, -1e9};
    for (const Placement& p : j.world.placed)
        if (p.group == group) {
            const double at[3] = {p.x, p.y, p.z}, r = std::max(p.box[0], p.box[2]);
            for (int i = 0; i < 3; i++) lo[i] = std::min(lo[i], at[i] - (i == 1 ? 0 : r)), hi[i] = std::max(hi[i], at[i] + (i == 1 ? 0 : r));
        }
    if (file.empty() || lo[0] > hi[0]) {
        std::set<std::string> groups;
        for (const Placement& p : j.world.placed)
            if (!p.group.empty()) groups.insert(p.group);
        std::string all;
        for (const std::string& g : groups) all += " '" + g + "'";
        return "erro: uso: plan <arquivo> <corte em m acima do chao do predio> <predio>; predios:" + all;
    }
    const double top = lo[1] + cut;
    std::map<std::string, double> bottom;  // a placed piece stands on its y: a wall starting under the cut stays
    for (const Placement& p : j.world.placed) bottom[p.name] = p.y;
    std::vector<DrawItem> scene = drawer.scene(v, j.world);
    std::erase_if(scene, [&](const DrawItem& d) {  // what starts above the cut, over the building: ceilings, upper floors, roof
        if (d.object < 0 || d.object >= int(j.world.state.objects.size())) return false;
        const Object& o = j.world.state.objects[size_t(d.object)];
        const Vector3 p = j.world.physics.position(o.body);
        const auto b = bottom.find(o.name);
        return (b == bottom.end() ? p.y : b->second) > top && p.x >= lo[0] - 1 && p.x <= hi[0] + 1 && p.z >= lo[2] - 1 && p.z <= hi[2] + 1;
    });
    View view;
    const double cx = (lo[0] + hi[0]) / 2, cz = (lo[2] + hi[2]) / 2, half = std::tan(FIELD_OF_VIEW / 2);
    const double far = std::max((hi[2] - lo[2]) / 2 + 1.5, ((hi[0] - lo[0]) / 2 + 1.5) * H / W) / half;
    view.target[0] = float(cx), view.target[1] = float(lo[1]), view.target[2] = float(cz);
    view.yaw = 3.14159265f, view.tilt = 1.55f, view.distance = float(far + (top - lo[1]));
    const Image shot = v.photo(W, H, view, scene, build_lighting(j.world, view.target), Overlay{}, drawer.puppets.characters);
    const std::string path = save(shot, dir, file);
    if (path.empty()) return "erro: nao consegui gravar a foto";
    const double hz = view.distance * half, hx = hz * W / H;  // seen at the floor
    char text[220];
    std::snprintf(text, sizeof text, "planta salva: %s (norte em cima; esquerda x %.1f, direita x %.1f; cima z %.1f, baixo z %.1f; corte em y %.1f)",
                  path.c_str(), cx + hx, cx - hx, cz + hz, cz - hz, top);
    return text;
}

// "room <file> <x> <z> [y]": eye at x z (height y, or 1.6 m over the ground), six photos 60 degrees apart from north.
std::string inside(Game& j, Drawer& drawer, Video& v, std::istringstream& in, const std::string& dir) {
    std::string file;
    double x = 0, z = 0, y = -1e9;
    if (!(in >> file >> x >> z)) return "erro: uso: room <arquivo> <x> <z> [altura do olho]";
    if (!(in >> y)) {  // standing on the ground, or on a floor piece just above it
        const double ground = terrain_height(j.world.terrain, x, z);
        double floor = ground;
        for (const Placement& p : j.world.placed) {
            const double c = std::cos(p.yaw * 0.0174533), s = std::sin(p.yaw * 0.0174533), lx = (x - p.x) * c - (z - p.z) * s,
                         lz = (x - p.x) * s + (z - p.z) * c, top = p.y + 2 * p.box[1];
            if (std::fabs(lx) <= p.box[0] && std::fabs(lz) <= p.box[2] && top > floor && top < ground + 1.5) floor = top;
        }
        y = floor + 1.6;
    }
    const std::vector<DrawItem> scene = drawer.scene(v, j.world);
    constexpr int w = 320, h = 240;
    Image all;
    all.width = w * 3, all.height = h * 2;
    all.rgba.assign(size_t(all.width) * size_t(all.height) * 4, 0);
    for (int k = 0; k < 6; k++) {  // 0 north, then turning east (+x is west)
        const double a = k * 3.14159265 / 3, dx = -std::sin(a), dz = std::cos(a);
        View view;
        view.target[0] = float(x + dx), view.target[1] = float(y), view.target[2] = float(z + dz);
        view.yaw = float(std::atan2(-dx, -dz)), view.tilt = 0, view.distance = 1;
        const Image shot = v.photo(w, h, view, scene, build_lighting(j.world, view.target), Overlay{}, drawer.puppets.characters);
        for (int r = 0; r < h && r < shot.height; r++)
            std::copy_n(&shot.rgba[size_t(r) * size_t(shot.width) * 4], size_t(w) * 4, &all.rgba[(size_t((k / 3) * h + r) * size_t(all.width) + size_t(k % 3) * w) * 4]);
    }
    const std::string path = save(all, dir, file);
    return path.empty() ? "erro: nao consegui gravar a foto" : "fotos salvas: " + path + " (olho em y " + std::to_string(y).substr(0, 5) + "; em cima: norte, nordeste, sudeste; embaixo: sul, sudoeste, noroeste)";
}

}  // namespace

std::string photo_command(Game& j, Drawer& drawer, Video& v, const std::string& line, const std::string& dir) {
    std::istringstream in(line);
    std::string verb;
    in >> verb;
    if (verb == "frames") return frames(j, drawer, v, line.substr(7), dir);
    if (verb == "plan") return plan(j, drawer, v, in, dir);
    if (verb == "room") return inside(j, drawer, v, in, dir);
    return "";
}
