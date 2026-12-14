#pragma once
#include "video.h"
#include <deque>
#include <string>
#include <vector>

// On-screen measurements (F3): frames per second, worst frame of the last seconds, simulation time per
// step, what was drawn, terrain chunks and memory. Presentation only.
class FrameMeter {
public:
    void frame(double seconds_now, double frame_ms, double sim_ms, double scene_ms);
    std::vector<std::string> lines(const FrameStats& gpu, size_t chunks) const;
    // c: also the pad's sticks as they are (to choose the dead zone).
    Overlay draw(const Font& font, int width, int height, const FrameStats& gpu, size_t chunks, const Controls* c = nullptr) const;
    double worst_ms() const;  // worst frame in the last 5 seconds
    // Whole run (since the start): frames, average frames per second, worst frame and frames above 33 ms.
    std::string summary() const;

private:
    struct Sample {
        double at, frame_ms, sim_ms;
    };
    std::deque<Sample> samples;
    long frames = 0, slow = 0;
    double total_s = 0, worst_all = 0, worst_sim_all = 0, worst_scene_all = 0;
};

double memory_mb();  // memory used by this program (resident), in MB; 0 if unknown
