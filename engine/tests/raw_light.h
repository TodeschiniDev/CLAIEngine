// Tests that measure the scene's own light pixel by pixel: no glow or tone curve after it.
#pragma once
#include "video.h"
inline Lighting raw_light() {
    Lighting l;
    l.tone = false;
    return l;
}
