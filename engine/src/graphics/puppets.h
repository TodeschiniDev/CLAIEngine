#pragma once
#include "video.h"
#include "world.h"
#include <memory>
#include <string>
#include <vector>

struct Smoothing;

// Animated characters: objects whose archetype has animations{} are drawn with the owner's skinned model
// instead of the blockout. The clip follows what the body does (still, walking, running, in the air) and
// the model faces where it moves; a held item (weapon) follows its bone. Presentation only: the simulation
// never reads any of this. Missing files: the object keeps its blockout (and the reason is noted once).
class Puppets {
public:
    explicit Puppets(std::string assets_folder);
    ~Puppets();
    // Fills 'characters' for this frame. Objects drawn here get their blockout hidden in 'scene' (whose first
    // items are the objects, in order) and their held items added to it.
    void update(Video& video, const World& w, const Smoothing* smooth, std::vector<DrawItem>& scene);
    void reset();  // new match
    std::vector<SkinnedItem> characters;
    // What they wear (Archetype::wear): pieces of other archetypes, drawn by the Drawer like any model.
    struct Worn {
        std::string archetype;
        Mat4 model;
        bool ghost = false;
    };
    std::vector<Worn> worn;
    std::string notes;
    // What the object's puppet plays now ("" = no puppet). For the tests.
    std::string playing(const std::string& object) const;
    // Where its hips, hands, feet and head are in the world as last drawn ("" = no puppet). For Claude ("limbs").
    std::string limbs(const std::string& object) const;
    // How many cm of each part of the body are inside a plain wall ("inside <name> <piece>").
    std::string inside(const World& w, const std::string& object, const std::string& piece);
    // Where a joint ("Hips", "LeftHand"...) was drawn last, in the world. False: no puppet or no such joint.
    bool joint_at(const std::string& object, const std::string& joint, float out[3]) const;
    // Where the tip of what it holds (a gun's muzzle) was drawn last. False: it holds nothing.
    bool tip_at(const std::string& object, float out[3]) const;

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};
