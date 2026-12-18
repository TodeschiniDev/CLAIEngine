// Several bases on one map (owner, 18/12/2026): <map>/bases/<name>.base each (base_file.h), <map>/bases/atual.txt names the one
// the map opens with. An older map: <map>/base.base alone is the base FIRST_BASE (the editor's first save moves it).
#pragma once
#include <string>
#include <vector>

inline constexpr const char* FIRST_BASE = "Base 1";

std::vector<std::string> base_names(const std::string& map_folder);  // in name order
std::string current_base(const std::string& map_folder);             // atual.txt, else the first; "" = the map has none
std::string base_path(const std::string& map_folder, const std::string& name);  // its file; "" = no such base
std::string base_name_problem(const std::string& name);  // "" = a good name (letters, digits, spaces, - and _; up to 40)
std::string free_base_name(const std::string& map_folder);  // "Base <n>", the first not taken
