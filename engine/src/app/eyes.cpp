#include "eyes.h"
#include <cstdio>

std::string eyes_answer(const std::string& line, const Eyes& e, int width, int height) {
    const World& w = e.game.world;
    auto is = [&](const char* start) { return line.rfind(start, 0) == 0; };
    if (is("limbs ")) {  // limbs <name>: where its hands and feet are drawn (world)
        const std::string r = e.drawer.puppets.limbs(line.substr(6));
        return r.empty() ? "erro: nao e um personagem animado" : r;
    }
    if (char who[100], piece[100]; std::sscanf(line.c_str(), "inside %99s %99s", who, piece) == 2) return e.drawer.puppets.inside(w, who, piece);
    if (is("camera ")) return e.rig.turn(e.view, line);  // camera giro / inclina <graus>
    if (is("hold ")) return e.keys.hold(line);           // hold aim|fire on|off
    if (line == "camera") {  // where the view is and where the followed character's hips fall on screen
        float hips[3];
        const bool drawn = e.drawer.puppets.joint_at(w.camera.follow, "Hips", hips);
        return describe_view(e.view, drawn ? hips : nullptr, width, height) + "; " + camera_room(e.view, w);
    }
    if (is("look ")) return look_command(e.look, w, line.substr(5));
    return "";
}
