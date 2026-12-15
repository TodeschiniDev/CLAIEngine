// A sound from its recipe: recorded files (a folder: each file one take) or made up (synth.cpp), parts mixed in.
#include "takes.h"
#include "synth.h"
#include <algorithm>
#include <cmath>
#include <filesystem>

namespace {

namespace fs = std::filesystem;

std::vector<std::string> files_of(const std::string& path) {
    std::vector<std::string> all;
    std::error_code e;
    if (!fs::is_directory(path, e)) return fs::exists(path, e) ? std::vector<std::string>{path} : all;
    for (const auto& f : fs::directory_iterator(path, e)) {
        std::string x = f.path().extension().string();
        std::transform(x.begin(), x.end(), x.begin(), [](unsigned char c) { return char(std::tolower(c)); });
        if (x == ".wav" || x == ".mp3" || x == ".flac") all.push_back(f.path().string());
    }
    std::sort(all.begin(), all.end());  // the same order on every machine
    return all;
}

}  // namespace

std::vector<std::vector<float>> make_takes(const SoundRecipe& r, const std::string& assets, const SoundReader& read,
                                           std::string& problems) {
    std::vector<std::vector<float>> takes;
    if (!r.file.empty()) {
        for (const std::string& f : files_of(assets + "/" + r.file)) {
            std::vector<float> a = read(f);
            if (a.empty()) continue;
            for (float& v : a) v *= float(r.volume);
            takes.push_back(std::move(a));
        }
        if (!takes.empty()) return takes;
        problems += "som '" + r.name + "': nada em " + r.file + "; ";
        if (r.parts.empty()) return takes;  // nothing to make instead: silent
    }
    std::vector<float> all = synthesize(r);
    for (const SoundRecipe& p : r.parts) {
        if (p.file.empty()) continue;
        const std::vector<std::string> f = files_of(assets + "/" + p.file);
        const std::vector<float>& one = f.empty() ? std::vector<float>{} : read(f[0]);
        if (one.empty()) problems += "som '" + r.name + "': nada em " + p.file + "; ";
        const size_t from = size_t(p.at * SAMPLE_RATE);
        if (all.size() < from + one.size()) all.resize(from + one.size());
        for (size_t i = 0; i < one.size(); i++) all[from + i] = std::tanh(all[from + i] + one[i] * float(p.volume * r.volume));
    }
    takes.push_back(std::move(all));
    return takes;
}
