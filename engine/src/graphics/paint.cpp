// The paint on the sides of placed blocks (Placement::paint): a sheet 8 mm thick over each painted side.
#include "scene.h"
#include <algorithm>
#include <unordered_map>

void add_paint(const World& w, const SceneMeshes& meshes, std::vector<DrawItem>& scene) {
    constexpr float THICK = 0.004f;  // half
    std::unordered_map<std::string, size_t> index;
    for (const Placement& p : w.placed) {
        if (std::all_of(p.paint.begin(), p.paint.end(), [](int c) { return c < 0; })) continue;
        if (index.empty())
            for (size_t i = 0; i < w.state.objects.size(); i++) index[w.state.objects[i].name] = i;
        auto at = index.find(p.name);
        if (at == index.end() || at->second >= scene.size() || scene[at->second].mesh != meshes.cube) continue;  // a model: its own colors
        const DrawItem block = scene[at->second];
        for (int side = 0; side < 6; side++) {
            const int color = p.paint[size_t(side)], axis = side / 2;
            if (color < 0) continue;
            const float half = float(p.box[axis]);
            Mat4 sheet;  // in the block's own space, -1 to 1; a little short: where two blocks meet its rim would show
            for (int i = 0; i < 3; i++) sheet.m[i * 5] = std::max(0.5f, 1 - 0.004f / float(p.box[i]));
            sheet.m[axis * 5] = THICK / half, sheet.m[12 + axis] = (side % 2 ? -1 : 1) * (1 + THICK / half);
            DrawItem d = block;
            d.model = block.model * sheet, d.shadow = false;
            for (int i = 0; i < 3; i++) d.color[i] = float(color >> (16 - 8 * i) & 255) / 255;
            scene.push_back(d);
        }
    }
}
