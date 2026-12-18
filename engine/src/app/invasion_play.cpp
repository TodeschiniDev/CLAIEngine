// Choosing a base and an entry, and keeping each invasion's recording (invasion_play.h).
#include "invasion_play.h"
#include "base_file.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace {

bool read_base_of(const std::string& folder, const std::string& map, BaseFile& b) {
    try {
        return read_base(read_text_file(folder + "/maps/" + map + "/base.base"), b).empty();
    } catch (const std::exception&) {
        return false;
    }
}

std::string side(const FencePoint& p) {  // where the entry is, seen from the lot's middle (file coordinates; +z north, +x west)
    if (std::fabs(p.z) >= std::fabs(p.x)) return p.z >= 0 ? "norte" : "sul";
    return p.x >= 0 ? "oeste" : "leste";
}

}  // namespace

bool InvasionPlay::act(const std::string& a, Menus& menus, const std::string& folder, bool& again) {
    std::istringstream in(a);
    std::string verb, which;
    in >> verb >> which;
    again = false;
    if (verb == "invade_pick") {
        std::vector<std::pair<std::string, std::string>> bases;
        std::error_code e;
        if (fs::is_directory(folder + "/maps", e))
            for (const auto& m : fs::directory_iterator(folder + "/maps", e))
                if (fs::exists(m.path() / "base.base")) bases.push_back({m.path().filename().string(), "invade_base " + m.path().filename().string()});
        std::sort(bases.begin(), bases.end());
        menus.show_list(bases.empty() ? "Nenhuma base para invadir" : "invade_which", bases);
        return true;
    }
    if (verb == "invade_base") {
        BaseFile b;
        std::vector<std::pair<std::string, std::string>> entries;
        if (read_base_of(folder, which, b))
            for (size_t i = 0; i < b.lot.entries.size(); i++)
                entries.push_back({"Entrada " + std::to_string(i + 1) + " (" + side(b.lot.entries[i]) + ")", "invade " + which + " " + std::to_string(i + 1)});
        menus.show_list(entries.empty() ? "Sem entradas: marque no editor (Invasão)" : "invade_entry", entries);
        return true;
    }
    if (verb == "invade") {
        int n = 0;
        if (!(in >> n) || n < 1) return true;
        map = which, entry = n, again = true;
        return true;
    }
    if (verb == "invade_off") {
        again = on(), entry = 0, map.clear();
        return true;
    }
    return false;
}

void InvasionPlay::begin(Game& j) {
    kept = false;
    if (on()) j.queue.push_back({0, -1, "invade " + std::to_string(entry)});
}

std::string InvasionPlay::keep(const Game& j, const std::string& folder) {
    if (!on() || kept) return "";
    kept = true;
    char stamp[32];
    const std::time_t now = std::time(nullptr);
    std::strftime(stamp, sizeof stamp, "%d%m_%H%M%S", std::localtime(&now));
    std::error_code e;
    fs::create_directories(folder + "/recordings", e);
    const std::string path = folder + "/recordings/invasao_" + map + "_" + stamp + ".txt";
    std::ofstream(path, std::ios::binary) << to_text(j.recording);
    return "invasao gravada: " + path;
}
