// --photo: a test photo of the level (simulated card) at a step, then exit. Used by the tests of each game.
#include "app.h"
#include "camera_rig.h"
#include "drawer.h"
#include "frame_meter.h"
#include "scene.h"
#include <cctype>
#include <stdexcept>

std::string photo_name(const std::string& line) {
    std::string name = line.size() > 6 ? line.substr(6) : "conversation";
    for (char ch : name)
        if (!std::isalnum((unsigned char)ch) && ch != '_' && ch != '-') return "";
    return name;
}

// --photo out.png [steps] [width] [height] [yaw]: yaw = where the camera stands around what it follows (radians).
int test_photo(const GameConfig& cfg, const std::string& out, long steps, int width, int height, float yaw) {
    Video v(Video::Mode::test);
    load_engine_shaders(v);
    Drawer drawer(v, assets_folder(cfg.folder));
    drawer.wait_for_terrain = true;
    std::string error;
    auto j = new_match(cfg.folder, error, cfg.map);
    if (!j) throw std::runtime_error(error);
    for (long i = 0; i < steps; i++) {
        step_once(*j);
        if (i >= steps - 60) drawer.scene(v, j->world);  // the last second: animations get going
    }
    View view;
    view.yaw = yaw;
    CameraRig rig;  // a level with camera{}: the photo looks at what it follows
    if (!j->world.camera.follow.empty()) rig.update(view, j->world, Controls{}, 1.0f);
    if (!save_png(out, v.photo(width, height, view, drawer.scene(v, j->world), build_lighting(j->world, view.target),
                                  build_overlay(j->world, width, height, &view), drawer.puppets.characters)))
        throw std::runtime_error("nao consegui gravar " + out);
    session_log("foto salva: " + out + " (passo " + std::to_string(steps) + ")");
    return 0;
}

std::string meter_answer(const FrameMeter& meter, Video& v, Drawer& drawer, const World& w, const float target[3]) {
    std::string all;
    for (const std::string& l : meter.lines(v.stats(), drawer.terrain.loaded())) all += l + "; ";
    for (const Lighting::Lamp& l : build_lighting(w, target).lamps) {
        char text[96];
        std::snprintf(text, sizeof text, "lampada %.1f %.1f %.1f forca %.2f; ", l.at[0], l.at[1], l.at[2], l.color[0]);
        all += text;
    }
    return all;
}
