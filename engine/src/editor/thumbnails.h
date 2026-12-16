// Pictures of the pieces for the editor's catalog: the engine photographs each archetype's model alone (seen
// from a corner, above) and keeps the picture on this computer (editor folder, thumbs/), not in git. A picture
// is made again when the model file, its scale or this rule change. Animated characters and pieces without a
// model have none (the panel shows an icon).
#pragma once
#include "model.h"
#include <map>
#include <string>
#include <vector>

class Thumbnails {
public:
    explicit Thumbnails(std::string game_folder) : folder(std::move(game_folder)) {}
    // The picture as the panel draws it (SDL_GPUTexture*), or nullptr while not made yet (then it is asked for)
    // or when the piece has none.
    void* picture(const std::string& archetype);
    // A picture file (the owner's notes) and its size; nullptr while not read yet or unreadable.
    void* file(const std::string& path, float& width, float& height);
    // Between frames: loads or makes a few of the asked pictures (at most one photo per call, so it never stalls).
    void work(Video& video, ModelCache& models, const World& w);

private:
    struct Entry {
        int texture = -1;
        bool done = false;
        float width = 0, height = 0;
    };
    std::string folder;
    std::map<std::string, Entry> entries;
    std::map<std::string, Entry> files;
    std::vector<std::string> asked;
    Video* video = nullptr;
};

constexpr int THUMB_SIZE = 128;  // pixels (square)
constexpr int THUMB_RULE = 1;    // how the picture is taken: a change makes them all again
