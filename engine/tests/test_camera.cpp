// Third person camera (camera_rig.h): every side and tilt beside walls, in a corridor, in a corner, in the open.
// Rules: the eye keeps off the walls, nothing between it and the character, the character on screen or
// faded (the eye right by it), the player's own tilt kept, never higher than the game allows, no jumps from one frame to the next.
#include "camera_rig.h"
#include "collision_mesh.h"
#include "support.h"
#include <cmath>
#include <cstdlib>
#include <vector>

namespace {

constexpr float DT = 1 / 60.0f, TOP = 1.0f, HEIGHT = 0.7f;

struct Wall { double x, z, half_x, half_z; };  // 3 m tall

// The player (1.8 m) stands at 0,0.
void place(Game& j, const std::vector<Wall>& walls) {
    j.scripts.run_text("ground {}\ncharacter { name = 'hero', x = 0, y = 0.9, z = 0 }\n"
                       "camera { follow = 'hero', distance = 3.5, height = 0.7, shoulder = 0.6, top = 1, tilt_up = 72, tilt_down = 20 }\n",
                       "camera.lua", j.world);
    for (const Wall& w : walls) {
        Object o;
        o.name = "wall" + std::to_string(j.world.state.objects.size());
        o.half_height = 1.5, o.half_x = w.half_x, o.half_z = w.half_z;
        o.origin = {w.x, 1.5, w.z}, o.movable = false;
        add_object(j.world, o);
    }
    for (int i = 0; i < 30; i++) step_once(j);
}

// Turns all the way round at several tilts, one degree per frame; checks the rules on the way.
void sweep(const std::vector<Wall>& walls, const char* where) {
    Game j;
    place(j, walls);
    const Object* hero = find_object(j.world, "hero");
    const Vector3 p = j.world.physics.position(hero->body);
    const float hips[3] = {float(p.x), float(p.y), float(p.z)};
    float least_room = 9, highest = -9, longest = 0, tilted = 0;
    int off = 0, frames = 0, between = 0;
    for (int deg = -15; deg <= 70; deg += 17) {
        CameraRig rig;
        View view;
        rig.turn(view, "camera giro 0"), rig.turn(view, "camera inclina " + std::to_string(deg));
        for (int i = 0; i < 90; i++) rig.update(view, j.world, {}, DT, nullptr, hips);  // settles
        float before[3], eye[3];
        view.eye(before);
        for (int yaw = 0; yaw < 360; yaw++, frames++) {
            rig.turn(view, "camera giro " + std::to_string(yaw));
            rig.update(view, j.world, {}, DT, nullptr, hips);
            view.eye(eye);
            const std::string room = camera_room(view, j.world);
            least_room = std::fmin(least_room, std::strtof(room.c_str() + room.find("(sem tras) ") + 11, nullptr));
            between += contains(room, "ALGO ENTRE");
            tilted = std::fmax(tilted, std::fabs(view.tilt * 57.2958f - float(deg)));
            bool seen = false;  // a shoulder, the neck or the head
            for (float s : {-0.25f, 0.0f, 0.25f})
                for (float up : {0.45f, 0.8f}) {
                    const float part[3] = {hips[0] + s * std::cos(view.yaw), hips[1] + up, hips[2] - s * std::sin(view.yaw)};
                    seen = seen || contains(describe_view(view, part, 1280, 720), "(dentro)");
                }
            off += view.distance > 1 && !seen;  // closer than that it may be beside the picture
            highest = std::fmax(highest, eye[1] - float(p.y) - HEIGHT);
            longest = std::fmax(longest, std::hypot(eye[0] - before[0], eye[1] - before[1], eye[2] - before[2]));
            for (int k = 0; k < 3; k++) before[k] = eye[k];
        }
    }
    char b[200];
    std::snprintf(b, sizeof b, "%s: folga %.2f, acima %.2f, maior salto %.2f, fora da tela %d, algo entre %d, de %d, inclinou sozinha %.1f", where,
                  least_room, highest, longest, off, between, frames, tilted);
    if (std::getenv("CAMERA_NUMBERS")) std::printf("%s\n", b);
    check(least_room >= 0.25f && highest <= TOP + 0.01f && longest <= 0.35f && off == 0 && between == 0 && tilted < 0.1f, b);
}

// Up a wall, over it, down, a second standing against it, then away: the eye stays behind at the same distance and
// tilt, the wall opens while it hides the character, and counts again once the eye is through.
void climb() {
    Game j;
    place(j, {});
    Archetype a;
    a.name = a.visual = "wall";
    j.world.archetypes["wall"] = a;
    auto shape = std::make_shared<CollisionMesh>();
    shape->boxes = {0, 1.5f, 0, 6, 1.5f, 0.1f};
    j.world.collisions["wall"] = shape;
    Object o;
    o.name = "w", o.archetype = "wall", o.shape = ShapeKind::mesh, o.movable = false, o.half_height = 1.5, o.origin = {0, 1.5, -0.6};
    add_object(j.world, o);
    Object* hero = const_cast<Object*>(find_object(j.world, "hero"));
    auto name = [&](const char* key, const char* text) { hero->values[key].text = true, hero->values[key].str = text; };
    CameraRig rig;
    View view;
    rig.turn(view, "camera giro 0"), rig.turn(view, "camera inclina 10");
    float before[3] = {0, 0, 0}, eye[3], longest = 0, least = 9, steepest = 0, opened = 0;
    int off = 0;
    bool ignored = false;
    for (int i = -90; i < 360; i++) {  // 1.4 s of climb as measured in ProjetoFOB: up in 0.6, down by 1.3
        const float t = float(i) / 60;
        auto ease = [](float x) { return x = std::fmin(1.0f, std::fmax(0.0f, x)), x * x * (3 - 2 * x); };
        const float up = 2.6f * (ease(t / 0.7f) - ease((t - 0.75f) / 0.55f)), z = -1.0f * ease((t - 0.4f) / 0.8f) - 2 * std::fmax(0.0f, t - 2.5f);
        if (i == 0) name("pose", "climb"), name("camera_through", "w");
        if (i == 84) hero->values.erase("pose");
        j.world.physics.place(hero->body, {0, 0.9, z});
        const float hips[3] = {0, 0.9f + up, z};
        rig.update(view, j.world, {}, DT, nullptr, hips);
        view.eye(eye);
        if (i > 0) {
            longest = std::fmax(longest, std::hypot(eye[0] - before[0], eye[1] - before[1], eye[2] - before[2]));
            least = std::fmin(least, view.distance), steepest = std::fmax(steepest, view.tilt * 57.2958f);
            const float head[3] = {0, hips[1] + 0.7f, z};
            off += !contains(describe_view(view, head, 1280, 720), "(dentro)");
            if (i == 140) opened = view.cut, ignored = !rig.through().empty();
        }
        for (int k = 0; k < 3; k++) before[k] = eye[k];
    }
    char b[200];
    std::snprintf(b, sizeof b, "salto %.2f, distancia min %.2f, inclinacao max %.0f, cabeca fora %d, aberto %.1f, parede ignorada %d e no fim %d, aberto no fim %.1f",
                  longest, least, steepest, off, opened, ignored, !rig.through().empty(), view.cut);
    if (std::getenv("CAMERA_NUMBERS")) std::printf("%s\n", b);
    check(longest <= 0.15f && least > 3 && steepest < 20 && off == 0 && opened == 1 && ignored && rig.through().empty() && view.cut == 0, b);
}

}  // namespace

void tests_camera() {
    test("coice: a vista sobe com o tiro e volta sozinha; puxar o mouse para baixo conta", [] {
        auto shoot = [](float pull) {
            Game j;
            j.scripts.run_text("ground {}\nbox { name = 'p', y = 1 }\ncamera { follow = 'p' }", "f.lua", j.world);
            CameraRig rig;
            View v;
            v.tilt = 0.2f;
            Object& o = j.world.state.objects.back();
            o.values["shots"] = Value{false, 0}, o.values["kick"] = Value{false, 2};
            for (int i = 0; i < 30; i++) rig.update(v, j.world, {}, 1 / 60.0f);
            const float before = v.tilt;
            o.values["shots"] = Value{false, 1};
            float least = before;
            for (int i = 0; i < 120; i++) {
                Controls c;
                if (i < 10) c.mouse_dy = pull;
                rig.update(v, j.world, c, 1 / 60.0f), least = std::min(least, v.tilt);
            }
            return std::pair<float, float>{before - least, v.tilt - before};
        };
        const auto [up, left] = shoot(0);
        check(up > 0.02f && std::fabs(left) < 0.003f, "subiu " + num(up) + ", sobrou " + num(left));
        check(std::fabs(shoot(1).second) < 0.006f, "puxou 10 pontos: nao desce duas vezes, sobrou " + num(shoot(1).second));
    });
    test("camera: open ground", [] { sweep({}, "aberto"); });
    test("camera: beside a wall", [] { sweep({{0, 0.45, 6, 0.1}}, "parede"); });
    test("camera: corridor", [] { sweep({{1, 0, 0.1, 8}, {-1, 0, 0.1, 8}}, "corredor"); });
    test("camera: corner", [] { sweep({{0, 0.45, 6, 0.1}, {0.45, 0, 0.1, 6}}, "canto"); });
    test("camera: over a wall and away, seen through it", climb);
}
