#include "ghost.h"
#include "editing.h"
#include <cmath>

void connect_models(Editor& editor, Video& video, ModelCache& models, std::function<World&()> world) {
    editor.measure = [&video, &models, world](const std::string& archetype, float half[3]) {
        return ensure_archetype(world(), archetype) && models.half_size(video, world(), archetype, half);
    };
    // Pivot in the middle of its base: a prop. On a corner: made to fit the grid (walls, floors, roofs).
    editor.centered = [&video, &models, world](const std::string& archetype) {
        float middle[3], half[3];
        World& w = world();
        return ensure_archetype(w, archetype) && models.box_of(video, w.archetypes.at(archetype), middle, half) &&
               std::fabs(middle[0]) < 0.4f * half[0] + 0.05f && std::fabs(middle[2]) < 0.4f * half[2] + 0.05f;
    };
}

void add_ghost(const Editor& e, Video& video, ModelCache& models, const World& w, const SceneMeshes& meshes, std::vector<DrawItem>& scene) {
    if (!e.on || !e.ghost) return;
    Archetype piece;
    const Archetype* a = w.archetypes.count(e.place_archetype) ? &w.archetypes.at(e.place_archetype)
                         : kit_archetype(w, e.place_archetype, piece) ? &piece : nullptr;
    if (!a) return;
    const float half_turn = e.place_yaw * 3.14159265f / 360, q[4] = {0, std::sin(half_turn), 0, std::cos(half_turn)};
    DrawItem d;
    d.shadow = false, d.glow = 0.45f;
    const std::vector<int>& parts = models.parts_of(video, *a);
    for (int mesh : parts) {
        d.mesh = mesh, d.model = Mat4::object(e.ghost_at, q, float(a->scale));
        scene.push_back(d);
    }
    if (!parts.empty()) return;
    const float middle[3] = {e.ghost_at[0], e.ghost_at[1] + 0.5f, e.ghost_at[2]};  // no model: a cube
    d.mesh = meshes.cube, d.model = Mat4::object(middle, q, 0.5f);
    scene.push_back(d);
}
