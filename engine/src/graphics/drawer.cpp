#include "drawer.h"

Drawer::Drawer(Video& video, const std::string& assets) : models(assets) {
    meshes.cube = video.upload(cube());
    meshes.sphere = video.upload(sphere());
    meshes.capsule = video.upload(capsule());
}

std::vector<DrawItem> Drawer::scene(Video& video, const World& w) {
    terrain.sync(video, w);
    std::vector<DrawItem> s = build_scene(w, meshes);
    // build_scene puts one item per object first, in the same order: swap the blockout for the model.
    for (size_t i = 0; i < w.state.objects.size() && i < s.size(); i++) {
        const Object& o = w.state.objects[i];
        if (o.archetype.empty()) continue;
        const int mesh = models.mesh_for(video, w, o.archetype);
        if (mesh < 0) continue;
        const Vector3 p = w.physics.position(o.body);
        float q[4];
        w.physics.rotation(o.body, q);
        const float base[3] = {float(p.x), float(p.y - o.half_height), float(p.z)};  // model pivot at the base
        s[i].mesh = mesh;
        s[i].model = Mat4::object(base, q, float(w.archetypes.at(o.archetype).scale));
        s[i].color[0] = s[i].color[1] = s[i].color[2] = 1;  // the model brings its own colors
    }
    const int tree = models.mesh_for(video, w, "tree"), rock = models.mesh_for(video, w, "rock");
    terrain.add_to_scene(w, meshes, s, tree, rock);
    return s;
}

void Drawer::reset(Video& video) { terrain.reset(video); }
