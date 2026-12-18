#pragma once
#include "drawer.h"
#include "video.h"
#include "steering.h"
#include "commands.h"
#include "drawer.h"
#include <optional>
#include <string>
#include "world.h"

// Third person camera (camera{} of the level): behind the shoulder of the followed object, turned by the
// mouse, the right stick or Q/E; the wheel brings it closer. The eye is a ball that goes from the head to the
// shoulder and back from there, and stops at what it touches: never inside a hill or a wall (test_camera.cpp). Presentation only.
class CameraRig {
public:
    // Updates the view for this frame. Returns false when the level has no camera{} (free camera).
    // hips: where the followed character's hips were drawn (nullptr = no puppet). While it plays a pose (climbing a
    // wall...) the camera rises with them, smoothly, so it keeps the character in view and looks over the wall;
    // the value "camera_over" (a piece's name, set by the game) keeps it over that piece while it hides the character.
    // A plain wall named in "camera_through" instead: from the pose until it is no longer in the way the eye goes
    // through it, at the same angle and distance, and it opens around the character (View::cut).
    bool update(View& view, const World& w, const Controls& c, float dt, const Smoothing* smooth = nullptr,
                const float* hips = nullptr);
    const std::vector<uint32_t>& through() const { return wall; }  // the pieces the eye ignores now
    // Conversation: "camera giro <deg>" (0 = eye at +z), "camera inclina <deg>" (the player's tilt, up > 0).
    std::string turn(View& view, const std::string& line);

private:
    bool ignore_wall(const World& w, const Object& o, const float head[3], const float eye[3]);
    void add_corners(const World& w, const Object& o, const float head[3], const float dir[3], float most);
    void open(View& view, const World& w, const Object& o, const float body[3], float dt);

    float lower = 0;  // meters down, from the value "camera_lower" (crouched)
    float peek[2] = {0, 0};  // meters x, z the head moves, from the values "camera_peek_x" / "_z" (around a corner)
    float aimed = 0;  // 0 to 1: how far in for aiming (value "aiming", camera{ aim_distance })
    void kick(const Object& o, float dt, float pulled);
    double shots = -1;     // the value "shots" last seen: one more = a shot, the view jumps (values "kick", "kick_side": degrees)
    float push = 0, push_side = 0, risen = 0, rested = 0;  // still to jump, how much to come back, since the last shot (s)
    float zoom = 1;   // the mouse wheel: a part of the game's distance (1 = as the game says)
    float lift = 0;   // meters the target is raised now (follows the drawn hips during a pose)
    float tilt = -9;  // the player's own tilt (mouse, stick); the view may be raised over it (below)
    float over = 0;   // extra tilt now: during a pose and just after, the eye goes over a wall instead of into it
    float side = 0, back = -1;  // meters over the right shoulder (< 0: the left) and behind it now (-1 = not placed yet)
    std::vector<uint32_t> wall;   // camera_through: the wall and the pieces in line with it, while it lasts
    std::vector<uint32_t> corners;  // walls that meet it, once one comes between too (the camera turned past a corner)
    float wall_top = 0;
    float ride = 0, speed = 0;    // meanwhile: the head's height (world) the eye follows, softly, and its speed
    float opening = 0;            // how open the wall is
};

// Claude's eyes (conversation): a camera held on a character from a chosen side, and a strip of photos of a
// movement from several sides at once. The owner's camera is untouched until "look off".
struct Look {
    std::string target;
    float yaw = 0;          // where the eye stands around the target (world, radians; fixed when chosen)
    float distance = 3.5f, height = 1.0f, tilt = 0.12f;
};

// "look <name> [front|back|side|side2|top|<degrees>] [distance] [height]" (side: from its left; degrees from
// its front) or "look off". Sets 'look'; the answer says what changed.
std::string look_command(std::optional<Look>& look, const World& w, const std::string& args);
// The view for 'look' now. False when the target is gone.
bool aim(const Look& look, const World& w, View& view);
// "frames <name> <every steps> <count> <file> [sides...]": steps the match, one photo per side every 'every'
// steps, all in one picture (a row per moment, a column per side) at <dir>/<file>.png. Default sides: side, front.
// A side may say its distance and height: "side:6:1.8".
std::string frames(Game& j, Drawer& drawer, Video& v, const std::string& args, const std::string& dir);  // look.cpp
// "frames ...", "plan <file> <cut m> <building>" (from above, what is over the cut hidden), "room <file> <x> <z> [y]"
// (six photos around a point): plan_photo.cpp. "" = not one of them.
std::string photo_command(Game& j, Drawer& drawer, Video& v, const std::string& line, const std::string& dir);
// "photo <name>": the name, if it is only letters, digits, _ and - ("conversation" when none); "" = not a good one.
std::string photo_name(const std::string& line);
class FrameMeter;
// "meter": what F3 shows, and the lamps that shine on screen, nearest first (app_photo.cpp).
std::string meter_answer(const FrameMeter& meter, Video& v, Drawer& drawer, const World& w, const float target[3]);
// "camera": where the view is, how far, and where 'point' (e.g. the hips) falls on a width x height screen
// (0..1 from the top left; outside = off screen). point nullptr = only the view.
std::string describe_view(const View& view, const float* point, int width, int height);
// How much room the eye has (conversation "camera"): nearest geometry along its 6 sides, within 1 m.
std::string camera_room(const View& view, const World& w);
// The editor's camera by conversation: "edit look <degrees>" (tilt, 90 = from above), "edit go <x> <z> <distance>"
// (over a place of the map). "" = not one of these.
std::string view_command(const std::string& line, View& view, const World& w);
