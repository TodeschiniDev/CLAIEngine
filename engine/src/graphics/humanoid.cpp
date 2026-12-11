#include "humanoid.h"
#include <cctype>
#include <map>

namespace {

// Mixamo and Unreal names (simplified) -> the Unity humanoid names used by Tripo and the Asset Store (simplified).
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
        // Unreal's mannequin (pelvis, spine_01, upperarm_l, thumb_01_l...), as in the Ultimate Traversal clips.
        r["pelvis"] = "hips", r["spine01"] = "spine", r["spine02"] = "chest", r["spine03"] = "upperchest", r["neck01"] = "neck";
        for (auto [s, side] : {std::pair<std::string, std::string>{"l", "left"}, {"r", "right"}}) {
            r["clavicle" + s] = side + "shoulder", r["upperarm" + s] = side + "upperarm", r["lowerarm" + s] = side + "lowerarm";
            r["hand" + s] = side + "hand", r["thigh" + s] = side + "upperleg", r["calf" + s] = side + "lowerleg";
            r["foot" + s] = side + "foot", r["ball" + s] = side + "toes";
            for (std::string finger : {"thumb", "index", "middle", "ring", "pinky"}) {
                r[finger + "01" + s] = side + finger + "proximal";
                r[finger + "02" + s] = side + finger + "intermediate";
                r[finger + "03" + s] = side + finger + "distal";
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

