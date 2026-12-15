// Saved versions of a map: whole copies of its files in <map>/versions/<id>/ (map.lua, placed.lua, terrain/,
// roads/, patrols/; version.txt: the name and the date). Each is a map by itself: "valley/versions/<id>" loads.
#pragma once
#include <string>
#include <vector>

struct MapVersion {
    std::string id, name, when;  // id: the folder; when: "15/12/2026 14:30"
};

std::vector<MapVersion> map_versions(const std::string& map_folder);  // newest first
// Copies what the map's files say now. id "" = a new one, named by the date. Returns the id ("" = it did not work).
std::string save_version(const std::string& map_folder, const std::string& name, std::string id = "");
