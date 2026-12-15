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
    void play(const std::string& clip, bool loop, float fade_seconds = 0.2f, float from = 0);  // from: seconds in
    // Upper body (from the 'from' bone up, by name or humanoid role, e.g. "Spine") plays 'clip' over whatever the
    // legs play: holding a rifle while walking or running. Empty clip = off. Fades in and out.
    // "LeftShoulder+RightShoulder": from those two up (the arms only).
    // Pace::legs: arms swinging over another walk, in step with it, "phase" of a cycle ahead. Pace::still: held
    // at that phase, only breathing. Both keep the direction of their own clip, whatever way the hips lean.
    enum class Pace { own, legs, still };
    void upper_body(const std::string& clip, const std::string& from, bool loop, float fade_seconds = 0.25f, Pace pace = Pace::own, float phase = 0);
    void update(float dt, float rate = 1);
    // The playing clip at exactly 'time' seconds, faded in by 'weight' (0..1): the game says where a pose is, so
    // going back in time (the editor's rewind) shows the right frame. Then call update(0).
    void hold(float time, float weight);
    // After update: bends the arm (or leg) of 'end' so that joint reaches 'target' (model space), keeping the
    // elbow on the side it is now. Weight 0 to 1.
    void reach(int end, const float target[3], float weight = 1);
    // A hand holding something: its palm (middle of the finger roots) on 'target', keeping the angle the clip
    // gives it, turned by 'turn' (model space rotation, columns; identity = as the clip). The arm bends to get
    // there and the forearm takes half of the wrist's new twist.
    void grip(int hand, const float target[3], const std::array<float, 16>& turn);
    // Leans the back (the three joints under the head's neck and the neck) until the joint 'end' is at 'target',
    // ending turned as 'turn' (the face keeps looking where it was).
    void lean(int end, const float target[3], const float turn[4]);
    void rotation(int joint, float out[4]) const;       // model space quaternion (x, y, z, w)
    void set_rotation(int joint, const float want[4]);  // the same, set: its position stays
    const std::string& playing() const;
    float length(const std::string& clip) const;  // seconds (0 = no such clip)
    // Per skin bone: mesh space -> posed (columns), for the GPU.
    const std::vector<std::array<float, 16>>& skin() const { return skin_; }
    // Posed joint in model space (columns), e.g. the hand that holds a weapon. By name, or by role in a
    // humanoid rig ("mixamorig:RightHand" also finds "Right_Hand"). -1 = not found.
    int find_joint(const std::string& name) const;
    std::array<float, 16> joint(int j) const;
    int parent(int j) const;  // -1 = the root

private:
    void solve(int end, const float target[3], float weight);  // one two-bone pass
    bool palm_center(int hand, float out[3]) const;
    void pose_changed();  // locals -> model space and skin again
    void keep_upright();  // animator_ik.cpp
    struct Impl;
    std::unique_ptr<Impl> d;
    std::vector<std::array<float, 16>> skin_;
};
