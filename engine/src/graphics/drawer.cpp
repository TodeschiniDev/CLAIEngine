#include "drawer.h"
#include "stairs.h"
#include "lamps.h"
#include "fence_skins.h"
#include <algorithm>
#include <cmath>

void load_engine_shaders(Video& v) {
    v.load_shaders(CLAI_SHADERS_BIN "/scene.vert.spv", CLAI_SHADERS_BIN "/scene.frag.spv");
    v.load_overlay(CLAI_SHADERS_BIN "/overlay.vert.spv", CLAI_SHADERS_BIN "/overlay.frag.spv", CLAI_FONT);
    v.load_skinned_shaders(CLAI_SHADERS_BIN "/skinned.vert.spv", CLAI_SHADERS_BIN "/skinned.frag.spv");
    v.load_veil(CLAI_SHADERS_BIN "/veil.vert.spv", CLAI_SHADERS_BIN "/veil.frag.spv");
}

Drawer::Drawer(Video& video, const std::string& assets) : models(assets), puppets(assets) {
    video.load_pictures(CLAI_SHADERS_BIN "/picture.frag.spv", assets);  // icon{}
    terrain.roads_folder = assets.empty() ? "" : assets + "/roads";
    meshes.cube = video.upload(cube());
    meshes.sphere = video.upload(sphere());
    meshes.capsule = video.upload(capsule());
}

void Smoothing::remember(const World& w) {
    before.clear();
    for (const Object& o : w.state.objects)
        if (o.movable) before[o.body] = w.physics.position(o.body);
}

Vector3 Smoothing::position(const World& w, const Object& o) const {
    const Vector3 now = w.physics.position(o.body);
    auto it = before.find(o.body);
    if (it == before.end()) return now;
    const Vector3& b = it->second;
    return {b.x + (now.x - b.x) * alpha, b.y + (now.y - b.y) * alpha, b.z + (now.z - b.z) * alpha};
}

// A flight of stairs: its box (already in 'first', with its sides) becomes the steps; the first one there, the others in 'more'.
static void add_steps(double under, const Object& o, DrawItem& first, std::vector<DrawItem>& more) {
    const StairSide side{o.half_x, o.half_height, o.half_z, under};
    const Mat4 box = first.model;
    for (int i = 0; i < stair_steps(o.half_height); i++) {
        double middle[3], half[3];
        stair_step(side, i, middle, half);
        const double whole[3] = {o.half_x, o.half_height, o.half_z};
        Mat4 step;
        for (int k = 0; k < 3; k++) step.m[k * 5] = float(half[k] / whole[k]), step.m[12 + k] = float(middle[k] / whole[k]);
        DrawItem d = first;
        d.model = box * step;
        if (i == 0) first.model = d.model;
        else more.push_back(d);
    }
}

// A railing: its box becomes posts 1.4 m apart (or less) and three bars; the first post there, the others in 'more'.
static void add_rail(const Object& o, DrawItem& first, std::vector<DrawItem>& more) {
    constexpr double THICK = 0.022;  // m: half of a post
    const int along = o.half_x >= o.half_z ? 0 : 2;
    const double long_side = std::max(o.half_x, o.half_z), whole[3] = {o.half_x, o.half_height, o.half_z};
    const int gaps = std::max(1, int(std::ceil(2 * long_side / 1.4)));
    const Mat4 box = first.model;
    bool placed = false;
    auto add = [&](double at, double up, double half_long, double half_up, double half_deep) {  // from the middle of the piece
        double middle[3] = {0, up, 0}, half[3] = {half_deep, half_up, half_deep};
        middle[along] = at, half[along] = half_long;
        Mat4 part;
        for (int k = 0; k < 3; k++) part.m[k * 5] = float(half[k] / whole[k]), part.m[12 + k] = float(middle[k] / whole[k]);
        DrawItem d = first;
        d.model = box * part;
        if (placed) more.push_back(d);
        else first.model = d.model, placed = true;
    };
    for (int i = 0; i <= gaps; i++) add((long_side - THICK) * (2.0 * i / gaps - 1), 0, THICK, o.half_height, THICK);
    for (int k = 1; k <= 3; k++) add(0, o.half_height * (2 * k / 3.0 - 1) - THICK, long_side, k == 3 ? THICK : THICK * 0.8, k == 3 ? THICK * 1.4 : THICK * 0.7);
}

std::vector<DrawItem> Drawer::scene(Video& video, const World& w, const Smoothing* smooth) {
    terrain.sync(video, w, wait_for_terrain);
    if (!terrain.notes.empty()) models.notes += terrain.notes, terrain.notes.clear();  // the window says them
    std::vector<DrawItem> s = build_scene(w, meshes);
    if (smooth)  // build_scene put one item per object first, in order: move each to its smoothed place
        for (size_t i = 0; i < w.state.objects.size() && i < s.size(); i++) {
            const Object& o = w.state.objects[i];
            const Vector3 now = w.physics.position(o.body), at = smooth->position(w, o);
            s[i].model.m[12] += float(at.x - now.x), s[i].model.m[13] += float(at.y - now.y), s[i].model.m[14] += float(at.z - now.z);
        }
    for (size_t i = 0; i < w.state.objects.size() && i < s.size() && !ghost.empty(); i++) s[i].ghost = w.state.objects[i].name == ghost;
    // build_scene puts one item per object first, in the same order: swap the blockout for the model (its first
    // part there, the other parts at the end).
    std::vector<DrawItem> more;
    for (size_t i = 0; i < w.state.objects.size() && i < s.size() && !cut.empty(); i++)
        s[i].cut = std::find(cut.begin(), cut.end(), w.state.objects[i].body) != cut.end();
    for (size_t i = 0; i < w.state.objects.size() && i < s.size(); i++) {
        const Object& o = w.state.objects[i];
        s[i].object = int(i);
        if (o.archetype.empty()) continue;
        const std::vector<int>& parts = models.parts_for(video, w, o.archetype);
        if (parts.empty()) {
            s[i].grain = o.shape == ShapeKind::box;  // a block: concrete from the shader
            const auto kind = w.archetypes.find(o.archetype);
            if (kind != w.archetypes.end() && kind->second.lit_glow > 0) {  // lights up as it gets dark
                const float dark = w.daylight.exists ? float(1 - sky_at(hour_now(w)).day) : 0;
                for (int c = 0; c < 3; c++) s[i].color[c] += (kind->second.lit[c] - s[i].color[c]) * dark;
                s[i].glow = float(kind->second.lit_glow) * dark, s[i].grain = false;
            }  // a piece may have none (what the fences are made of)
            if (kind != w.archetypes.end() && kind->second.glass) s[i].glass = true, s[i].shadow = false, s[i].grain = false;
            if (const int skin = o.shape == ShapeKind::box ? models.block_for(video, w, o.archetype) : -1; skin >= 0) s[i].mesh = skin;
            if (kind != w.archetypes.end() && kind->second.bush) std::fill(s[i].model.m, s[i].model.m + 12, 0.0f), s[i].shadow = false;  // only its grass is seen (grass.h)
            if (o.shape == ShapeKind::box && kind != w.archetypes.end() && kind->second.rail) add_rail(o, s[i], more);
            if (o.shape == ShapeKind::box && kind != w.archetypes.end() && kind->second.stairs) add_steps(kind->second.stairs_under, o, s[i], more);
            continue;
        }
        const Vector3 p = smooth ? smooth->position(w, o) : w.physics.position(o.body);
        float q[4];
        w.physics.rotation(o.body, q);
        const float base[3] = {float(p.x), float(p.y - o.half_height), float(p.z)};  // model pivot at the base
        s[i].mesh = parts[0];
        if (!cut.empty() && o.archetype.find("_Dress") != std::string::npos) s[i].cut = true;  // trims over walls: they open with them
        s[i].model = Mat4::object(base, q, float(w.archetypes.at(o.archetype).scale));
        s[i].color[0] = s[i].color[1] = s[i].color[2] = 1;  // the model brings its own colors
        for (size_t k = 1; k < parts.size(); k++) more.push_back(s[i]), more.back().mesh = parts[k];
        const float dark = w.daylight.exists ? float(1 - sky_at(hour_now(w)).day) : 0;
        auto shine = [&](DrawItem& d) {  // lamps and screens of the model (material names)
            const int k = models.shine(d.mesh);
            if (k) d.glow = k == 2 ? 1.6f : 1 + 4 * dark;
        };
        shine(s[i]);
        for (size_t k = more.size() - (parts.size() - 1); k < more.size(); k++) shine(more[k]);
    }
    s.insert(s.end(), more.begin(), more.end());
    add_fence_skins(video, w, models, cut, s);
    add_paint(w, meshes, s);
    puppets.update(video, w, smooth, s);
    for (const Puppets::Worn& piece : puppets.worn)
        for (int mesh : models.parts_for(video, w, piece.archetype)) {
            DrawItem d;
            d.mesh = mesh, d.model = piece.model, d.ghost = piece.ghost, d.color[0] = d.color[1] = d.color[2] = 1;
            s.push_back(d);
        }
    add_traces(w, meshes, [&](const std::string& who, float out[3]) { return puppets.tip_at(who, out); }, s);
    add_marks(w, meshes, s);
    add_bulbs(w, meshes, s);
    if (const BeaconNow b = beacon_now(w); b.there && !w.beacon.head.empty() && w.archetypes.count(w.beacon.head)) {
        const double turn = std::atan2(-std::cos(b.angle), -std::sin(b.angle));  // its front, -z, along the beam
        const float q[4] = {0, float(std::sin(turn / 2)), 0, float(std::cos(turn / 2))};
        for (int mesh : models.parts_for(video, w, w.beacon.head)) {
            DrawItem d;
            d.mesh = mesh, d.model = Mat4::object(b.at, q, 1), d.color[0] = d.color[1] = d.color[2] = 1;  // with a shadow: else the rain makes puddles on it
            s.push_back(d);
        }
    }
    const std::vector<int>&tree = models.parts_for(video, w, "tree"), &rock = models.parts_for(video, w, "rock");
    terrain.add_to_scene(w, meshes, s, tree, rock);
    double x = terrain.around_x, z = terrain.around_z;  // the editor: around what the camera looks at
    for (const Object& o : w.state.objects)
        if (!terrain.around && o.name == w.terrain.focus) x = w.physics.position(o.body).x, z = w.physics.position(o.body).z;
    grass.add(video, w, x, z, wait_for_terrain, s);
    return s;
}

void Drawer::reset(Video& video, const World& next) {
    terrain.reset(video, next.terrain);
    puppets.reset();
}
