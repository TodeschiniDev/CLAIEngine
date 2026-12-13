// Iluminacao no formato que o shader de fragmento espera (uso interno de video.cpp).
#pragma once
#include "video.h"

// Toward the sun (unit), the same as in lighting.glsl.
constexpr float SUN_DIRECTION[3] = {0.37139068f, 0.74278135f, 0.55708601f};

// Uniformes do fragmento (std140: so vec4). Ver shaders/scene.frag.
struct LightUniforms {
    float sky[4], master[4], fog[4], info[4], eye[4];
    float points[16][4];
    float beacon[3][4];
    float edge[2][4];
    float sun_vp[16];  // where each point falls in the shadow map
    float shadow[4];   // map pixel (0 to 1), on, push along the normal (m)
    float ground[4];   // color of the ground around
    float cut_at[4], cut_size[4];  // the opening (View::cut): place, how open; half sizes
};

inline LightUniforms prepare_lighting(const Lighting& l, const float eye[3]) {
    LightUniforms u{};
    for (int i = 0; i < 3; i++) u.sky[i] = l.sky[i], u.fog[i] = l.fog[i], u.eye[i] = eye[i], u.ground[i] = l.ground[i];
    u.master[0] = l.ambient_light, u.master[1] = l.sun, u.master[2] = l.fog_start, u.master[3] = l.fog_end;
    u.info[0] = float(l.point_count), u.info[1] = l.has_beacon ? 1.0f : 0.0f;
    for (int k = 0; k < l.point_count && k < 8; k++) {
        const Lighting::Point& q = l.points[k];
        for (int i = 0; i < 3; i++) u.points[2 * k][i] = q.pos[i], u.points[2 * k + 1][i] = q.color[i];
        u.points[2 * k][3] = q.range, u.points[2 * k + 1][3] = q.intensity;
        u.edge[k / 4][k % 4] = q.edge;
    }
    for (int i = 0; i < 3; i++) u.beacon[0][i] = l.beacon_pos[i], u.beacon[1][i] = l.beacon_dir[i], u.beacon[2][i] = l.beacon_color[i];
    u.beacon[0][3] = l.beacon_range, u.beacon[1][3] = l.beacon_cos, u.beacon[2][3] = l.beacon_intensity;
    return u;
}

