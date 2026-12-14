#include "frame_meter.h"
#include <algorithm>
#include <cstdio>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#pragma comment(lib, "psapi")
#else
#include <fstream>
#include <unistd.h>
#endif

double memory_mb() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof pmc)) return double(pmc.WorkingSetSize) / (1024.0 * 1024.0);
    return 0;
#else
    std::ifstream f("/proc/self/statm");
    long pages = 0, resident = 0;
    if (!(f >> pages >> resident)) return 0;
    return double(resident) * double(sysconf(_SC_PAGESIZE)) / (1024.0 * 1024.0);
#endif
}

void FrameMeter::frame(double now, double frame_ms, double sim_ms, double scene_ms) {
    if (frames++ > 30) {  // the first frames (window opening, first chunks) do not count
        total_s += frame_ms / 1000, slow += frame_ms > 33.4;
        worst_all = std::max(worst_all, frame_ms), worst_sim_all = std::max(worst_sim_all, sim_ms);
        worst_scene_all = std::max(worst_scene_all, scene_ms);
    }
    samples.push_back({now, frame_ms, sim_ms});
    while (!samples.empty() && samples.front().at < now - 5) samples.pop_front();
}

double FrameMeter::worst_ms() const {
    double w = 0;
    for (const Sample& s : samples) w = std::max(w, s.frame_ms);
    return w;
}

std::vector<std::string> FrameMeter::lines(const FrameStats& gpu, size_t chunks) const {
    const double now = samples.empty() ? 0 : samples.back().at;
    int fps = 0;
    double sim = 0;
    for (const Sample& s : samples)
        if (s.at >= now - 1) fps++, sim = std::max(sim, s.sim_ms);
    char b[4][96];
    std::snprintf(b[0], sizeof b[0], "%d quadros/s  pior %.1f ms (5 s)", fps, worst_ms());
    std::snprintf(b[1], sizeof b[1], "simulacao %.2f ms por quadro (pior em 1 s)", sim);
    std::snprintf(b[2], sizeof b[2], "desenhados %u  fora da visao %u  chamadas %u", gpu.drawn, gpu.culled, gpu.batches);
    std::snprintf(b[3], sizeof b[3], "pedacos %zu  memoria %.0f MB", chunks, memory_mb());
    return {b[0], b[1], b[2], b[3]};
}

Overlay FrameMeter::draw(const Font& font, int width, int height, const FrameStats& gpu, size_t chunks, const Controls* c) const {
    Overlay o;
    const float size = std::max(12.0f, float(height) * 0.022f);
    std::vector<std::string> l = lines(gpu, chunks);
    if (char b[96]; c && c->gamepad_connected) {
        std::snprintf(b, sizeof b, "alavancas: esquerda %.2f  direita %.2f", std::hypot(c->pad_left[0], c->pad_left[1]), std::hypot(c->pad_right[0], c->pad_right[1]));
        l.push_back(b);
    }
    float wide = 0;
    for (const std::string& s : l) wide = std::max(wide, font.width(s, size));
    const float x = float(width) - wide - size, y = size * 0.5f;
    o.rects.push_back({x - size * 0.4f, y - size * 0.2f, wide + size * 0.8f, size * 1.3f * float(l.size()) + size * 0.3f, {0, 0, 0, 0.55f}});
    for (size_t i = 0; i < l.size(); i++) {
        Overlay::Text t;
        t.x = x, t.y = y + float(i) * size * 1.3f, t.size = size, t.text = l[i];
        t.color[0] = 0.85f, t.color[1] = 0.95f, t.color[2] = 0.85f, t.color[3] = 1;
        o.texts.push_back(t);
    }
    return o;
}

std::string FrameMeter::summary() const {
    const long counted = frames > 31 ? frames - 31 : 0;
    char b[240];
    std::snprintf(b, sizeof b,
                  "%ld quadros, media %.0f quadros/s, pior quadro %.1f ms, acima de 33 ms: %ld, pior simulacao %.2f ms, "
                  "pior montagem da cena %.2f ms, memoria %.0f MB",
                  counted, total_s > 0 ? double(counted) / total_s : 0, worst_all, slow, worst_sim_all, worst_scene_all, memory_mb());
    return b;
}
