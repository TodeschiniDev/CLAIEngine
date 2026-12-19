// The first still thing between two points (placing.cpp); people and loose things do not count, nor the pieces named.
#pragma once
#include "world.h"
#include <string>
#include <vector>

struct Hit {
    const Object* object = nullptr;  // nullptr: the ground (or a sidewalk)
    bool any = false;
    Vector3 at;
};

Hit still_hit(const World& w, Vector3 a, Vector3 b, const std::string& ignore, bool airy = false);  // airy: tall grass counts
Hit still_hit(const World& w, Vector3 a, Vector3 b, const std::vector<std::string>& ignore, bool airy = false);
