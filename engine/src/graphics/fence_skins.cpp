#include "fence_skins.h"
#include "gates.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <string>
#include <unordered_set>

void add_fence_skins(Video& video, const World& w, ModelCache& models, const std::vector<uint32_t>& cut, std::vector<DrawItem>& scene) {
    if (w.fence_skins.empty()) return;
    std::set<std::string> dressed;  // archetypes of blocks that have their models
    for (const auto& [kind, look] : w.fence_looks)
        if (!models.parts_for(video, w, look.piece).empty()) dressed.insert("fence_" + kind);
    std::unordered_set<std::string> opened;
    for (size_t i = 0; i < w.state.objects.size() && i < scene.size(); i++) {
        const Object& o = w.state.objects[i];
        if (!dressed.count(o.archetype)) continue;
        scene[i].model = Mat4::object(std::array<float, 3>{0, -10000, 0}.data(), std::array<float, 4>{0, 0, 0, 1}.data(), 0);  // the block: not seen
        if (std::find(cut.begin(), cut.end(), o.body) != cut.end()) opened.insert(o.name);
    }
    for (const FenceSkin& k : w.fence_skins) {
        const std::vector<int>& parts = models.parts_for(video, w, k.archetype);
        if (parts.empty()) continue;
        float at[3] = {float(k.x), float(k.y), float(k.z)};
        if (k.leaf)
            for (const Gate& g : w.gates)
                if (g.leaf.name == k.piece)
                    for (const Object& o : w.state.objects)
                        if (o.name == k.piece) at[0] += float(o.origin.x - g.leaf.x), at[2] += float(o.origin.z - g.leaf.z);
        const float half = float(k.yaw) * 3.14159265f / 360, q[4] = {0, std::sin(half), 0, std::cos(half)};
        Mat4 stretch;
        stretch.m[0] = float(k.along), stretch.m[5] = float(k.up);
        DrawItem d;
        d.model = Mat4::object(at, q, 1) * stretch, d.cut = opened.count(k.piece) > 0;
        for (int part : parts) d.mesh = part, scene.push_back(d);
    }
}
