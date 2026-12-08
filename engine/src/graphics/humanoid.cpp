#include "humanoid.h"
#include <cctype>
#include <map>

namespace {

// Mixamo names (simplified) -> the Unity humanoid names used by Tripo and the Asset Store (simplified).
const std::map<std::string, std::string>& mixamo_names() {
    static const std::map<std::string, std::string> m = [] {
        std::map<std::string, std::string> r = {{"spine1", "chest"}, {"spine2", "upperchest"}};
        for (std::string side : {"left", "right"}) {
            r[side + "arm"] = side + "upperarm", r[side + "forearm"] = side + "lowerarm";
            r[side + "upleg"] = side + "upperleg", r[side + "leg"] = side + "lowerleg";
            r[side + "toebase"] = side + "toes";
            for (std::string finger : {"thumb", "index", "middle", "ring", "pinky"}) {
                r[side + "hand" + finger + "1"] = side + finger + "proximal";
                r[side + "hand" + finger + "2"] = side + finger + "intermediate";
                r[side + "hand" + finger + "3"] = side + finger + "distal";
            }
        }
        return r;
    }();
    return m;
}

}  // namespace

std::string humanoid_name(const char* bone) {
    std::string s = bone, r;
    if (const size_t colon = s.rfind(':'); colon != std::string::npos) s = s.substr(colon + 1);
    for (char ch : s)
        if (ch != '_' && ch != ' ' && ch != '.') r += char(std::tolower(static_cast<unsigned char>(ch)));
    auto it = mixamo_names().find(r);
    return it == mixamo_names().end() ? r : it->second;
}

