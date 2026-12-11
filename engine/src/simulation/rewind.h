#pragma once
#include "commands.h"
#include <deque>
#include <string>
#include <vector>

// Going back in time (the editor's time bar): the last seconds of the match, a snapshot after each step and the
// inputs given, to look at a moment frame by frame and to play it again from there with other numbers (tuning).
// Only the window keeps it (memory: about 5 s); the simulation never reads it.
struct Rewind {
    size_t keep = 300;                                    // steps (5 s)
    std::deque<std::pair<uint64_t, Snapshot>> past;       // (state.step after it, snapshot), oldest first
    std::vector<InputEntry> inputs;                       // inputs of the kept steps (taken when going back)
    bool back = false;                                    // showing the past (editor)
    uint64_t first() const { return past.empty() ? 0 : past.front().first; }
    uint64_t last() const { return past.empty() ? 0 : past.back().first; }
};

// After each step played. A new match (step went back) starts it over.
void remember(Rewind& r, const Game& j);
// Shows that step (restores it); the answer says which.
std::string go_to(Rewind& r, Game& j, uint64_t step);
// From the step shown to the newest kept: the same inputs again, with the numbers as they are now.
std::string play_again(Rewind& r, Game& j);
// The kept steps around the pose playing at 'step' (some object's value "pose"): from = the step before it began,
// to = the one after it ended (clamped to what is kept). False if no pose plays there.
bool pose_span(const Rewind& r, uint64_t step, uint64_t& from, uint64_t& to);
// After a number changed: the same moves again from 'from', back on the step shown (live tuning while scrubbing).
std::string redo_from(Rewind& r, Game& j, uint64_t from);
// "Ver o lance": the pose of the frame shown, round and round; a number changed (redo) plays it again at once.
struct Watch {
    bool on = false, slow = false, redo = false;  // redo: a number changed while back in time
    uint64_t from = 0, to = 0;
    double frames = 0;
};
// The time bar's commands: "rewind <step>", "redo", "watch", "watch_slow". "" = not one of them.
std::string time_command(Rewind& r, Watch& w, Game& j, const std::string& command);
void watch_frame(Rewind& r, Watch& w, Game& j, double seconds);                         // once per drawn frame (editor)
// Playing on from the step shown: what came after it is dropped (recording and past).
void leave(Rewind& r, Game& j);
