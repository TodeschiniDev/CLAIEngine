#pragma once
#include "scene.h"
#include <map>
#include <utility>

// Tufts of wild grass on the open ground around the character (environment{ grass }: 0 = none, 1 = thick), only drawn:
// nobody touches it or hides in it. In patches, the same places every time; none on roads, steep ground, or under and
// inside pieces. Made by cells as they come near, kept while they stay.
class Grass {
public:
    // wait = true: every cell at once (photos and tests). x, z: the middle.
    void add(Video& video, const World& w, double x, double z, bool wait, std::vector<DrawItem>& scene);
    size_t tufts() const;

private:
    static constexpr int KINDS = 3;
    struct Tuft {
        float at[3], turn, size;
        int kind;
    };
    std::vector<Tuft> grow(const World& w, int cx, int cz, double thick) const;
    std::map<std::pair<int, int>, std::vector<Tuft>> cells;
    std::vector<Placement> placed;  // what the cells were made around
    TerrainConfig ground;           // and the ground they stand on
    uint64_t shape = 0;
    double thick_before = 0;
    int mesh[KINDS] = {-1, -1, -1};
};

// One tuft, about 1 m tall before its size: thin bent blades, darker at the foot.
Mesh grass_tuft(int kind);
