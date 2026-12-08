#pragma once
#include "drawer.h"
#include "video.h"
#include "world.h"

// Third person camera (camera{} of the level): behind the shoulder of the followed object, turned by the
// mouse, the right stick or Q/E; the wheel brings it closer. It never goes inside a hill or a wall: a ray
// from the head to the camera pulls it in front of whatever is in the way. Presentation only.
class CameraRig {
public:
    // Updates the view for this frame. Returns false when the level has no camera{} (free camera).
    bool update(View& view, const World& w, const Controls& c, float dt, const Smoothing* smooth = nullptr);

private:
    float zoom = -1;  // wanted distance (set from camera{} on the first frame)
};
