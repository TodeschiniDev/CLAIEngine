#pragma once
#include "character_asset.h"
#include <array>
#include <memory>
#include <string>
#include <vector>

// Plays a character's animations (ozz-animation): the current clip and, for a short moment after a change,
// the previous one fading out (smooth switch from walk to run). Gives the bone matrices for the GPU.
// Presentation only: never read by the simulation.
class Animator {
public:
    explicit Animator(const CharacterAsset& c);
    ~Animator();
    // Switches to 'clip' (no effect if it is already playing). Non-looping clips stop on their last pose.
    void play(const std::string& clip, bool loop, float fade_seconds = 0.2f);
    // Upper body (from the 'from' bone up, by name or humanoid role, e.g. "Spine") plays 'clip' over whatever the
    // legs play: holding a rifle while walking or running. Empty clip = off. Fades in and out.
    void upper_body(const std::string& clip, const std::string& from, bool loop, float fade_seconds = 0.25f);
    void update(float dt, float rate = 1);
    // After update: bends the arm (or leg) of 'end' so that joint reaches 'target' (model space), keeping the
    // elbow on the side it is now. Weight 0 to 1. With 'palm', the middle of its children (finger roots) goes
    // there instead of the joint itself (a hand holding something).
    void reach(int end, const float target[3], float weight = 1, bool palm = false);
    const std::string& playing() const;
    float length(const std::string& clip) const;  // seconds (0 = no such clip)
    // Per skin bone: mesh space -> posed (columns), for the GPU.
    const std::vector<std::array<float, 16>>& skin() const { return skin_; }
    // Posed joint in model space (columns), e.g. the hand that holds a weapon. By name, or by role in a
    // humanoid rig ("mixamorig:RightHand" also finds "Right_Hand"). -1 = not found.
    int find_joint(const std::string& name) const;
    std::array<float, 16> joint(int j) const;

private:
    void solve(int end, const float target[3], float weight);  // one two-bone pass
    struct Impl;
    std::unique_ptr<Impl> d;
    std::vector<std::array<float, 16>> skin_;
};
