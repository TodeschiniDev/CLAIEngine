#include "base_slots.h"
#include "commands.h"
#include <algorithm>
#include <cctype>
#include <filesystem>

namespace fs = std::filesystem;

std::vector<std::string> base_names(const std::string& map_folder) {
    std::vector<std::string> r;
    std::error_code e;
    if (fs::is_directory(map_folder + "/bases", e))
        for (const auto& f : fs::directory_iterator(map_folder + "/bases", e))
            if (f.path().extension() == ".base") r.push_back(f.path().stem().string());
    if (r.empty() && fs::exists(map_folder + "/base.base", e)) r.push_back(FIRST_BASE);
    std::sort(r.begin(), r.end());
    return r;
}

std::string current_base(const std::string& map_folder) {
    const std::vector<std::string> all = base_names(map_folder);
    if (all.empty()) return "";
    std::string chosen;
    try {
        if (fs::exists(map_folder + "/bases/atual.txt")) chosen = read_text_file(map_folder + "/bases/atual.txt");
    } catch (const std::exception&) {
    }
    while (!chosen.empty() && (chosen.back() == '\n' || chosen.back() == '\r' || chosen.back() == ' ')) chosen.pop_back();
    return std::find(all.begin(), all.end(), chosen) != all.end() ? chosen : all.front();
}

std::string base_path(const std::string& map_folder, const std::string& name) {
    std::error_code e;
    if (name.empty() || !base_name_problem(name).empty()) return "";
    if (const std::string own = map_folder + "/bases/" + name + ".base"; fs::exists(own, e)) return own;
    if (name == FIRST_BASE && fs::exists(map_folder + "/base.base", e)) return map_folder + "/base.base";
    return "";
}

std::string base_name_problem(const std::string& name) {
    if (name.empty() || name.size() > 40) return "o nome da base tem de 1 a 40 letras";
    if (name.front() == ' ' || name.back() == ' ') return "o nome da base nao comeca nem termina com espaco";
    for (const unsigned char c : name)
        if (!std::isalnum(c) && c != ' ' && c != '-' && c != '_') return "no nome da base: so letras sem acento, numeros, espaco, - e _";
    return "";
}

std::string free_base_name(const std::string& map_folder) {
    const std::vector<std::string> all = base_names(map_folder);
    for (int n = 1;; n++)
        if (std::string name = "Base " + std::to_string(n); std::find(all.begin(), all.end(), name) == all.end()) return name;
}
