// Lighting in the fragment shader's layout (internal to video.cpp).
#pragma once
#include "video.h"
#include <cmath>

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
    float sun_way[4], sun_color[4];
    float lamp_at[Lighting::MOST_LAMPS][4], lamp_way[Lighting::MOST_LAMPS][4], lamp_color[Lighting::MOST_LAMPS][4];  // (pos, range), (way, cos of the cone), rgb
    float lamp_vp[Lighting::MOST_LAMPS][16];
    float weather[4];  // wet ground (0 to 1)
    float rain_vp[16], rain[4];  // the rain's square of the shadow map (rain_place)
};

inline LightUniforms prepare_lighting(const Lighting& l, const float eye[3]) {
    LightUniforms u{};
    for (int i = 0; i < 3; i++) u.sky[i] = l.sky[i], u.fog[i] = l.fog[i], u.eye[i] = eye[i], u.ground[i] = l.ground[i];
    u.master[0] = l.ambient_light, u.master[1] = l.sun, u.master[2] = l.fog_start, u.master[3] = l.fog_end;
    for (int i = 0; i < 3; i++) u.sun_way[i] = l.sun_way[i], u.sun_color[i] = l.sun_color[i];
    for (size_t k = 0; k < l.lamps.size() && k < Lighting::MOST_LAMPS; k++) {
        const Lighting::Lamp& q = l.lamps[k];
        for (int i = 0; i < 3; i++) u.lamp_at[k][i] = q.at[i], u.lamp_way[k][i] = q.way[i], u.lamp_color[k][i] = q.color[i];
        u.lamp_at[k][3] = q.range, u.lamp_way[k][3] = std::cos(q.angle), u.info[2] = float(k + 1);
    }
    u.info[0] = float(l.point_count), u.info[1] = l.has_beacon ? (l.beacon_is_lamp ? 2.0f : 1.0f) : 0.0f, u.info[3] = l.shadow_soft, u.weather[0] = l.wet;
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

