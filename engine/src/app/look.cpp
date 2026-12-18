// Claude's eyes: a held camera on a character, and a strip of photos of a movement (look.h).
#include "camera_rig.h"
#include <algorithm>
#include "scene.h"
#include "terrain.h"
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <sstream>

namespace {

const Object* find(const World& w, const std::string& name) {
    for (const Object& o : w.state.objects)
        if (o.name == name) return &o;
    return nullptr;
}

double facing(const Object& o) {
    auto it = o.values.find("facing");
    return it == o.values.end() || it->second.text ? 0 : it->second.number;
}

// A side word or degrees from the object's front, optionally ":distance:height" -> a Look (false: not a side).
bool side_look(const Object& o, std::string side, Look& l) {
    constexpr float DEG = 0.0174533f;
    if (const size_t cut = side.find(':'); cut != std::string::npos) {
        float d = 0, h = l.height;
        if (std::sscanf(side.c_str() + cut, ":%f:%f", &d, &h) < 1 || d <= 0) return false;
        l.distance = d, l.height = h, side.resize(cut);
    }
    float angle = 0;
    if (side == "front") angle = 0;
    else if (side == "back") angle = 180;
    else if (side == "side") angle = 90;
    else if (side == "side2") angle = 270;
    else if (side == "top") angle = 180, l.tilt = 1.4f, l.distance = std::max(l.distance, 5.0f);
    else if (char* end = nullptr; angle = std::strtof(side.c_str(), &end), end == side.c_str() || *end) return false;
    l.target = o.name, l.yaw = float(facing(o)) + angle * DEG;
    return true;
}

}  // namespace

std::string look_command(std::optional<Look>& look, const World& w, const std::string& args) {
    std::istringstream in(args);
    std::string name, side = "side";
    in >> name;
    if (name == "off") return look.reset(), "camera do jogo de volta";
    const Object* o = find(w, name);
    if (!o) return "erro: nao ha objeto '" + name + "'. Uso: look <nome> [front|back|side|side2|top|graus] [distancia] [altura] | look off";
    in >> side;
    Look l;
    in >> l.distance >> l.height;
    if (!side_look(*o, side, l)) return "erro: lado '" + side + "': front, back, side, side2, top ou graus a partir da frente";
    look = l;
    return "camera em " + name + " (" + side + ", " + std::to_string(l.distance).substr(0, 4) + " m); 'look off' devolve";
}

bool aim(const Look& look, const World& w, View& view) {
    const Object* o = find(w, look.target);
    if (!o) return false;
    const Vector3 p = w.physics.position(o->body);
    view.target[0] = float(p.x), view.target[1] = float(p.y - o->half_height) + look.height, view.target[2] = float(p.z);
    view.yaw = look.yaw, view.tilt = look.tilt, view.distance = look.distance;
    return true;
}

std::string frames(Game& j, Drawer& drawer, Video& v, const std::string& args, const std::string& dir) {
    std::istringstream in(args);
    std::string name, file, side;
    long every = 0, count = 0;
    in >> name >> every >> count >> file;
    const Object* o = find(j.world, name);
    if (!o || every < 1 || count < 1 || count > 12 || file.empty())
        return "erro: uso: frames <nome> <passos entre fotos> <quantas, ate 12> <arquivo> [lados: front back side side2 top graus]";
    std::vector<Look> looks;
    while (in >> side) {
        Look l;
        if (!side_look(*o, side, l)) return "erro: lado '" + side + "'";
        looks.push_back(l);
    }
    if (looks.empty()) {
        for (const char* s : {"side", "front"}) looks.emplace_back(), side_look(*o, s, looks.back());
    }
    if (looks.size() > 4) return "erro: ate 4 lados";
    constexpr int W = 320, H = 240;
    Image all;
    all.width = W * int(looks.size()), all.height = H * int(count);
    all.rgba.assign(size_t(all.width) * size_t(all.height) * 4, 0);
    const uint64_t first = j.world.state.step;
    for (long row = 0; row < count; row++) {
        for (long s = 0; s < (row ? every : 0); s++) {
            step_once(j);
            drawer.scene(v, j.world);  // every step: the characters' clips move with the match
        }
        const std::vector<DrawItem> scene = drawer.scene(v, j.world);
        for (size_t col = 0; col < looks.size(); col++) {
            View view;
            if (!aim(looks[col], j.world, view)) return "erro: '" + name + "' sumiu";
            const Image shot = v.photo(W, H, view, scene, build_lighting(j.world, view.target), Overlay{}, drawer.puppets.characters);
            for (int y = 0; y < H && y < shot.height; y++)
                std::copy_n(&shot.rgba[size_t(y) * size_t(shot.width) * 4], size_t(W) * 4,
                            &all.rgba[(size_t(row * H + y) * size_t(all.width) + col * W) * 4]);
        }
    }
    std::filesystem::create_directories(dir);
    const std::string path = dir + "/" + file + ".png";
    if (!save_png(path, all)) return "erro: nao consegui gravar " + path;
    return "fotos salvas: " + path + " (passos " + std::to_string(first) + " a " + std::to_string(j.world.state.step) +
           "; linha = momento, coluna = lado)";
}

std::string describe_view(const View& view, const float* point, int width, int height) {
    float eye[3];
    view.eye(eye);
    char line[200];
    std::snprintf(line, sizeof line, "olho %.2f %.2f %.2f; alvo %.2f %.2f %.2f; distancia %.2f", eye[0], eye[1], eye[2],
                  view.target[0], view.target[1], view.target[2], view.distance);
    std::string r = line;
    if (!point) return r;
    // Camera axes (as View::ray): forward f, side s, up u; the point's angles against the field of view.
    float f[3] = {view.target[0] - eye[0], view.target[1] - eye[1], view.target[2] - eye[2]};
    auto unit = [](float v[3]) {
        const float n = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        for (int i = 0; i < 3; i++) v[i] /= n;
    };
    unit(f);
    float s[3] = {-f[2], 0, f[0]};
    unit(s);
    const float u[3] = {s[1] * f[2] - s[2] * f[1], s[2] * f[0] - s[0] * f[2], s[0] * f[1] - s[1] * f[0]};
    const float d[3] = {point[0] - eye[0], point[1] - eye[1], point[2] - eye[2]};
    const float depth = d[0] * f[0] + d[1] * f[1] + d[2] * f[2];
    if (depth <= 0.01f) return r + "; ponto atras da camera";
    const float half = std::tan(FIELD_OF_VIEW / 2), aspect = float(width) / float(height);
    const float x = (d[0] * s[0] + d[1] * s[1] + d[2] * s[2]) / depth / (half * aspect);
    const float y = (d[0] * u[0] + d[1] * u[1] + d[2] * u[2]) / depth / half;
    std::snprintf(line, sizeof line, "; ponto na tela %.2f %.2f (%s), a %.2f m", 0.5f + x / 2, 0.5f - y / 2,
                  std::fabs(x) <= 1 && std::fabs(y) <= 1 ? "dentro" : "FORA", depth);
    return r + line;
}

std::string view_command(const std::string& line, View& view, const World& w) {
    float degrees = 0, far = 0;
    double x = 0, z = 0;
    if (std::sscanf(line.c_str(), "edit look %f", &degrees) == 1) return view.tilt = std::clamp(degrees * 0.0174533f, -1.45f, 1.45f), "camera inclinada";
    if (std::sscanf(line.c_str(), "edit turn %f", &degrees) == 1) return view.yaw = degrees * 0.0174533f, "camera girada";  // 0: eye on +z, looking to -z
    if (std::sscanf(line.c_str(), "edit go %lf %lf %f", &x, &z, &far) != 3) return "";
    view.target[0] = float(x), view.target[1] = float(terrain_height(w.terrain, x, z)), view.target[2] = float(z), view.distance = far;
    return "camera em " + line.substr(8);
}
