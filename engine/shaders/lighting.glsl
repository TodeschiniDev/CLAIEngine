// Lighting shared by the scene shaders: general light (by direction, sky above, ground below) + fixed "sun", up to 8 point lights, the beacon
// beam and fog. Fragment uniforms in set 3 (SDL_GPU rule). Only vec4 (std140). See LightUniforms in light_gpu.h.
layout(set = 3, binding = 0) uniform Light {
  vec4 sky;       // rgb
  vec4 master;    // general light, sun, fog start, fog end
  vec4 fog;       // rgb
  vec4 info;      // point light count, has beacon, lamp count, sun shadow edge (map pixels)
  vec4 eye;       // camera position
  vec4 point_lights[16];  // pairs: (pos, range), (color, intensity)
  vec4 beacon[3];  // (pos, range), (direction, cos of the aperture), (color, intensity)
  vec4 edge[2];    // per point light: 0 = fades out slowly; e.g. 0.2 = strong up to the last 20% of the range
  mat4 sun_vp;     // where a point falls in the sun's shadow map
  vec4 shadow;     // map pixel (0 to 1), on, push along the normal (m)
  vec4 ground;     // rgb: color of the ground around (what it throws back up)
  vec4 cut_at;     // the opening in the pieces that hide the character: its place, how open (0 to 1)
  vec4 cut_size;   // half width, half height (m, at the character)
  vec4 sun_way;    // toward the sun or the moon (unit)
  vec4 sun_color;  // rgb
  vec4 lamp_at[12];     // place, range
  vec4 lamp_way[12];    // where it points, cos of the cone
  vec4 lamp_color[12];  // rgb
  mat4 lamp_vp[12];     // where a point falls in the lamp's square of the shadow map
  vec4 weather;         // wet ground (0 to 1): puddles (wet.glsl)
  mat4 rain_vp;         // the rain's square of the shadow map: the pieces seen from above
  vec4 rain;            // its top, height, width in the map (0 to 1), slack in depth (0 = no square)
};
#include "wet.glsl"
// The sun's shadow map (each fragment shader keeps binding 0 for its own texture).
layout(set = 2, binding = 1) uniform sampler2DShadow sun_shadow;

// 1 = the sun reaches the point, 0 = in shadow; soft edge: 16 answers on a square info.w map pixels to each side, each
// already blended by the card from 4 (0: one answer, hard edge). Outside the map: sunlit.
float sunlit(vec3 world_pos, vec3 n) {
  if (shadow.y < 0.5) return 1.0;
  vec4 p = sun_vp * vec4(world_pos + n * shadow.z, 1.0);
  vec2 uv = vec2(p.x * 0.5 + 0.5, 0.5 - p.y * 0.5);
  if (uv.x <= 0.0 || uv.x >= 1.0 || uv.y <= 0.0 || uv.y >= 1.0 || p.z >= 1.0) return 1.0;
  float sum = 0.0, step = info.w / 1.5 * shadow.x;
  for (int i = 0; i < 4; i++)
    for (int k = 0; k < 4; k++)
      sum += texture(sun_shadow, vec3((uv + (vec2(i, k) - 1.5) * step) * vec2(1.0, shadow.w), p.z - 0.0005 - 0.0002 * info.w));
  float edge = max(abs(p.x), abs(p.y));  // fades out near the map's border: no hard line where it ends
  return mix(sum / 16.0, 1.0, smoothstep(0.85, 1.0, edge));
}

// Lamp i on a point: a cone, weaker with distance (as light_at in lamps.cpp), stopped by what stands between. The
// lamps' views are squares of 512 under the sun's 2048 (4 in a row).
vec3 lamp_light(int i, vec3 n, vec3 world_pos) {
  vec3 d = lamp_at[i].xyz - world_pos;
  float dist = max(length(d), 0.001), rim = lamp_way[i].w;
  if (dist >= lamp_at[i].w) return vec3(0.0);
  float cone = smoothstep(rim, rim + (1.0 - rim) * 0.3, dot(-d / dist, lamp_way[i].xyz));
  float face = 0.12 + 0.88 * max(dot(n, d / dist), 0.0), a = 1.0 - dist / lamp_at[i].w;
  if (cone <= 0.0) return vec3(0.0);
  float lit = 1.0;
  if (shadow.y > 0.5) {
    vec4 p = lamp_vp[i] * vec4(world_pos + n * (0.02 + 0.01 * dist), 1.0);
    vec2 uv = clamp(vec2(p.x / p.w * 0.5 + 0.5, 0.5 - p.y / p.w * 0.5), 0.004, 0.996);
    vec2 corner = vec2(float(i % 4) * 0.25, shadow.w + float(i / 4) * shadow.w * 0.25), size = vec2(0.25, shadow.w * 0.25);
    float z = p.z / p.w - 0.0004;
    lit = 0.0;
    for (int k = 0; k < 4; k++) {
      vec2 off = vec2(float(k & 1) - 0.5, float(k >> 1) - 0.5) * (1.4 / 512.0);
      lit += 0.25 * texture(sun_shadow, vec3(corner + (uv + off) * size, z));
    }
  }
  return lamp_color[i].rgb * (a * a * cone * face * lit);
}

// The general light by direction: facing up gets the sky (as much light as before, a touch of the sky's color),
// facing down gets what the ground around throws back (less light, the ground's tint: green over grass, gray
// over streets); walls get a bit less (they see half the sky). Tints are relative to brightness: a dark night
// sky or dark asphalt changes the color, not the strength.
float brightness(vec3 c) { return max(dot(c, vec3(0.2126, 0.7152, 0.0722)), 0.02); }
vec3 sky_light(vec3 n) {
  vec3 above = mix(vec3(1.0), sky.rgb / max(brightness(sky.rgb), 0.05), 0.3);
  vec3 below = 0.5 * mix(vec3(1.0), ground.rgb / brightness(ground.rgb), 0.6);
  return master.x * mix(below, above, 0.5 + 0.5 * n.y);
}

// The air's color looking along 'way': the fog's, warmer and brighter toward the sun (light scattered in the haze).
// The same as the sky's horizon (post.frag), so far things melt into it.
vec3 haze(vec3 way) {
  float toward = max(dot(way, sun_way.xyz), 0.0);
  float low = smoothstep(0.4, 0.0, sun_way.y) * smoothstep(-0.3, -0.02, sun_way.y);
  float side = pow(max(dot(normalize(way.xz + 1e-5), normalize(sun_way.xz + 1e-5)), 0.0), 3.0) * pow(1.0 - clamp(way.y, 0.0, 1.0), 6.0);
  return fog.rgb + sun_color.rgb * (master.y * (0.35 * pow(toward, 6.0) + 0.15 * pow(toward, 1.5)) + low * 0.45 * side);
}

// How much of the sun a surface with a relief map may take (scene.frag): what the relief turns toward the sun on a wall that
// faces away from it is still in the wall's own shade (orange dots in the joints at dusk, owner 19/12/2026).
float sun_side = 1.0;

// Final color of a surface: base color lit (glow 1 = shines by itself, more = brighter), the shine, then the fog.
// rough: from the _R map, 0 = smooth as polished paint, 1 = no shine at all; < 0 = no map (no shine, as before).
vec3 shade_rough(vec3 base, float glow, vec3 normal, vec3 world_pos, float rough) {
  vec3 n = normalize(normal);
  float facing = dot(n, sun_way.xyz);
  vec3 light = sky_light(n) + sun_color.rgb * (sun_side * master.y * max(facing, 0.0) * (facing > 0.0 ? sunlit(world_pos, n) : 1.0));
  // The lamps' shine on smooth things (wet ground, puddles): their light, as the sun's below, toward the eye.
  vec3 lamp_shine = vec3(0.0), v = normalize(eye.xyz - world_pos);
  float a2 = max(rough * rough, 0.002), lamp_power = 2.0 / (a2 * a2) - 2.0;
  for (int i = 0; i < int(info.z); i++) {
    vec3 li = lamp_light(i, n, world_pos);
    light += li;
    if (rough >= 0.0 && rough < 0.7 && dot(li, li) > 0.0) {
      vec3 h = normalize(normalize(lamp_at[i].xyz - world_pos) + v);
      float f = 0.04 + 0.96 * pow(1.0 - max(dot(v, h), 0.0), 5.0);
      lamp_shine += li * min((lamp_power + 8.0) / 8.0 * pow(max(dot(n, h), 0.0), lamp_power) * f, 16.0);
    }
  }
  for (int i = 0; i < int(info.x); i++) {
    vec3 d = point_lights[2 * i].xyz - world_pos;
    float dist = max(length(d), 0.001);
    float reach = point_lights[2 * i].w, b = edge[i / 4][i % 4];
    float a = clamp(1.0 - dist / reach, 0.0, 1.0);
    float falloff = a * a, face = 0.25 + 0.75 * max(dot(n, d / dist), 0.0);
    if (b > 0.0) {  // disc of light with a sharp edge (where the light "counts" is visible on the ground)
      falloff = 1.0 - smoothstep(reach * (1.0 - b), reach, dist);
      face = 0.55 + 0.45 * max(dot(n, d / dist), 0.0);
    }
    light += point_lights[2 * i + 1].rgb * point_lights[2 * i + 1].w * falloff * face;
  }
  if (info.y > 0.5) {
    vec3 d = world_pos - beacon[0].xyz;
    float dist = max(length(d), 0.001);
    float cosang = dot(d / dist, beacon[1].xyz);
    float beam = smoothstep(beacon[1].w, mix(beacon[1].w, 1.0, 0.35), cosang);
    float a = clamp(1.0 - dist / beacon[0].w, 0.0, 1.0);
    float face = max(dot(n, -d / dist), 0.0);
    // Its own lantern (nearer than 0.6 m) only glows softly inside: the beam's hard edge does not fall on it.
    light += beacon[2].rgb * beacon[2].w * mix(0.12 * face, beam * a * (0.3 + 0.7 * face), smoothstep(0.55, 0.8, dist));
  }
  vec3 c = base * (glow > 1.0 ? vec3(glow) : mix(light, vec3(1.0), glow));  // above 1: brighter than white, glows around
  c += lamp_shine;
  if (rough >= 0.0) {  // shine: the sun's reflection (Blinn-Phong, normalized) and the sky seen at grazing angles
    float nv = max(dot(n, v), 0.0);
    float a = max(rough * rough, 0.002), power = 2.0 / (a * a) - 2.0;
    vec3 h = normalize(sun_way.xyz + v);
    float fres = 0.04 + 0.96 * pow(1.0 - max(dot(v, h), 0.0), 5.0);
    // (power + 8) / 8π, times π: the diffuse light here is base × light (no 1/π), so the shine is scaled the same way
    float sun_spec = (power + 8.0) / 8.0 * pow(max(dot(n, h), 0.0), power) * fres * max(facing, 0.0);
    if (facing > 0.0) sun_spec *= sunlit(world_pos, n);
    float sky_spec = (0.04 + 0.96 * pow(1.0 - nv, 5.0)) * (1.0 - rough) * (1.0 - rough);
    c += sun_color.rgb * (sun_side * master.y * min(sun_spec, 8.0)) + sky.rgb * sky_spec * master.x * 2.0;
  }
  if (master.w > master.z) {
    float f = clamp((length(world_pos - eye.xyz) - master.z) / (master.w - master.z), 0.0, 1.0);
    c = mix(c, haze(normalize(world_pos - eye.xyz)), f);
  }
  return c;
}

vec3 shade(vec3 base, float glow, vec3 normal, vec3 world_pos) { return shade_rough(base, glow, normal, world_pos, -1.0); }
