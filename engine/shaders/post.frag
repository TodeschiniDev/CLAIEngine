#version 450
#extension GL_GOOGLE_include_directive : require
// After the scene (post_gpu.cpp). Steps:
// 0, 1 glow (bloom): halves down to small images (0 keeps only what passes 'threshold'); 2 back up, each added to the
//   one above, so bright points spread wide and soft.
// 4 shade in corners (ambient occlusion), half size: from the depth, how much of the half-space around each point is
//   closed by what is near (within ao.x meters); 5 blurs it, not across depth jumps.
// 6 the sky, behind what was drawn (where the scene left it see-through): deeper up high, the fog's color at the
//   horizon, brighter and warmer toward the sun, the sun's (or moon's) disk; then it glows like the rest.
// 7 the finished picture with its edges smoothed, brought down to the screen's size when it was drawn larger (smooth.glsl).
// 3 final: scene × corner shade × exposure + glow, bright parts bent under 1 (no flat white), the rest as it was.
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 frag_color;
layout(set = 2, binding = 0) uniform sampler2D source;
layout(set = 2, binding = 1) uniform sampler2D glow;   // step 5: the depth
layout(set = 2, binding = 2) uniform sampler2D shade;  // step 3: the corner shade
layout(set = 2, binding = 3) uniform sampler2D depth_image;  // step 3: the scene's depth (the puddles' mirror)
layout(set = 2, binding = 4) uniform sampler2DShadow rain_map;  // step 3: where the rain falls (wet.glsl rain_open)
layout(set = 3, binding = 0) uniform Post {
  vec4 how;    // step, threshold, bloom strength, exposure
  vec4 texel;  // source's pixel size (0 to 1)
  vec4 view;   // half the view's width and height at 1 m, near, far
  vec4 ao;     // reach (m), strength, clouds (0 to 1)
  vec4 sky;    // rgb: the sky's color (made deeper up high); w: the general light
  vec4 horizon;  // rgb: the fog's; w: far mountains painted on the sky (0 = none, 1 = as high as usual)
  vec4 sun;    // toward the sun (or moon), its strength
  vec4 sun_color;
  vec4 cam_right, cam_up, cam_ahead;  // the camera's sides
  vec4 eye;    // the camera's place; w: wet ground (0 = no puddles to mirror)
  vec4 grade;  // color strength (1 = as is), sun shafts' strength
  mat4 vp;     // world to screen
  mat4 rain_vp;  // the rain's square (as lighting.glsl)
  vec4 rain;
  vec4 beacon[3];  // place and range; way and cos of the cone; color and how much it shows in the air
};
#include "wet.glsl"
#include "smooth.glsl"

vec3 sky_at(vec3 d) {
  vec3 high = sky.rgb * vec3(0.86, 0.92, 1.0);
  vec3 c = mix(horizon.rgb, high, pow(clamp(d.y, 0.0, 1.0), 0.45));
  float toward = max(dot(d, sun.xyz), 0.0);
  c += sun_color.rgb * sun.w * (0.35 * pow(toward, 6.0) + 0.15 * pow(toward, 1.5));  // as haze() in lighting.glsl
  // Low sun (dawn, dusk): a warm band along the horizon on its side, even once it has set.
  float low = smoothstep(0.4, 0.0, sun.y) * smoothstep(-0.3, -0.02, sun.y);
  vec2 flat_way = normalize(d.xz + 1e-5), flat_sun = normalize(sun.xz + 1e-5);
  c += sun_color.rgb * low * 0.45 * pow(max(dot(flat_way, flat_sun), 0.0), 3.0) * pow(1.0 - clamp(d.y, 0.0, 1.0), 6.0);
  if (ao.z > 0.0 && d.y > 0.0) {  // clouds: a layer far up, thinner toward the horizon
    vec2 at = d.xz / (d.y + 0.08) * 1.6;
    float n = noise3(vec3(at, 0.0)) * 0.5 + noise3(vec3(at * 2.3, 1.7)) * 0.3 + noise3(vec3(at * 5.1, 4.2)) * 0.2;
    float cover = smoothstep(1.0 - ao.z * 0.75, 1.15 - ao.z * 0.75, n) * smoothstep(0.0, 0.12, d.y);
    vec3 cloud = sky.w * vec3(0.95) + sun_color.rgb * sun.w * (0.6 + 0.6 * pow(toward, 4.0)) + sun_color.rgb * low * 0.4;
    c = mix(c, cloud * (0.75 + 0.25 * n), cover * 0.9);
  }
  c += sun_color.rgb * (sun.w * 12.0 + 1.5) * smoothstep(0.99955, 0.9998, toward) * step(-0.02, d.y);  // the disk
  if (horizon.w <= 0.0) return c;
  // Far mountains painted on the sky, two ridges and a line of pines, each lit by the hour and fading into the haze
  // with distance (the far ridge most). Heights in sine of the angle over the horizon.
  float a = atan(d.z, d.x), lit = sky.w + 0.7 * sun.w, edge = fwidth(d.y) + 1e-4;
  vec3 rock = vec3(0.42, 0.40, 0.30) * lit, pines = vec3(0.07, 0.11, 0.08) * lit;
  float far_ridge = horizon.w * (0.04 + 0.08 * pow(1.0 - abs(sin(a * 3.0 + 1.3)), 2.0) + 0.05 * pow(1.0 - abs(sin(a * 7.7 + 0.4)), 2.0) +
                                 0.025 * (1.0 - abs(sin(a * 19.0))) + 0.01 * (1.0 - abs(sin(a * 47.0))));
  float near_ridge = horizon.w * (0.02 + 0.05 * pow(1.0 - abs(sin(a * 2.3 + 4.1)), 2.0) + 0.03 * pow(1.0 - abs(sin(a * 9.1 + 2.2)), 2.0) +
                                  0.015 * (1.0 - abs(sin(a * 29.0 + 1.0))) + 0.006 * (1.0 - abs(sin(a * 71.0))));
  float tooth = 1.0 - abs(2.0 * fract(a * 180.0) - 1.0), clump = 0.5 + 0.5 * sin(a * 37.0) * sin(a * 11.0);
  float tree_line = 0.01 + 0.02 * tooth * clump;
  c = mix(c, mix(rock * 0.9, horizon.rgb, 0.45), smoothstep(-edge, edge, far_ridge - d.y));
  c = mix(c, mix(rock * 0.75, horizon.rgb, 0.22), smoothstep(-edge, edge, near_ridge - d.y));
  c = mix(c, mix(pines, horizon.rgb, 0.15), smoothstep(-edge, edge, tree_line - d.y));
  return c;
}

float bright(vec3 c) { return max(c.r, max(c.g, c.b)); }

vec3 down() {
  vec2 t = texel.xy;
  vec3 a = texture(source, uv + t * vec2(-1, -1)).rgb, b = texture(source, uv + t * vec2(1, -1)).rgb;
  vec3 c = texture(source, uv + t * vec2(-1, 1)).rgb, d = texture(source, uv + t * vec2(1, 1)).rgb;
  if (how.x > 0.5) return (a + b + c + d) * 0.25;
  // First step: each by 1/(1+brightness), so a lone bright pixel does not blink; then only what passes the threshold
  // (soft knee: starts a tenth below it).
  float wa = 1.0 / (1.0 + bright(a)), wb = 1.0 / (1.0 + bright(b)), wc = 1.0 / (1.0 + bright(c)), wd = 1.0 / (1.0 + bright(d));
  vec3 m = (a * wa + b * wb + c * wc + d * wd) / (wa + wb + wc + wd);
  float knee = how.y * 0.1, p = bright(m);
  float soft = clamp(p - how.y + knee, 0.0, 2.0 * knee);
  float keep = max(soft * soft / (4.0 * knee + 1e-4), p - how.y) / max(p, 1e-4);
  return m * keep;
}

vec3 up() {  // tent of 9 around: wide and soft
  vec2 t = texel.xy;
  vec3 s = texture(source, uv).rgb * 4.0;
  s += (texture(source, uv + vec2(t.x, 0)).rgb + texture(source, uv - vec2(t.x, 0)).rgb + texture(source, uv + vec2(0, t.y)).rgb +
        texture(source, uv - vec2(0, t.y)).rgb) * 2.0;
  s += texture(source, uv + t).rgb + texture(source, uv - t).rgb + texture(source, uv + vec2(t.x, -t.y)).rgb + texture(source, uv + vec2(-t.x, t.y)).rgb;
  return s / 16.0;
}

// Meters from the eye, from the depth image (0 near to 1 far, as Mat4::perspective makes it).
float meters(float depth) { return view.z * view.w / (view.w - depth * (view.w - view.z)); }
// The point seen at q, in the eye's space (eye at 0, looking down -z).
vec3 point_at(sampler2D depth, vec2 q) {
  float d = meters(texture(depth, q).r);
  return vec3(vec2(q.x * 2.0 - 1.0, 1.0 - q.y * 2.0) * view.xy * d, -d);
}

float corner_shade() {
  float depth = texture(source, uv).r;
  if (depth >= 0.99999) return 1.0;  // the sky
  vec3 p = point_at(source, uv);
  vec2 t = texel.xy;  // the depth's pixel
  // The surface's facing, from the nearer neighbor on each side (no false facing across an edge).
  vec3 l = point_at(source, uv - vec2(t.x, 0)), r = point_at(source, uv + vec2(t.x, 0));
  vec3 u = point_at(source, uv - vec2(0, t.y)), w = point_at(source, uv + vec2(0, t.y));
  vec3 dx = abs(r.z - p.z) < abs(p.z - l.z) ? r - p : p - l, dy = abs(w.z - p.z) < abs(p.z - u.z) ? w - p : p - u;
  vec3 n = normalize(cross(dx, dy));
  if (dot(n, p) > 0.0) n = -n;
  float d = -p.z, reach = ao.x;
  vec2 radius = min(reach / (2.0 * view.xy * d), vec2(0.15));  // the reach on the image
  float turn = 6.2831853 * fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
  float closed = 0.0;
  const int N = 12;
  for (int i = 0; i < N; i++) {
    float f = (float(i) + 0.5) / float(N), a = float(i) * 2.39996 + turn;
    vec3 v = point_at(source, uv + vec2(cos(a), sin(a)) * radius * sqrt(f)) - p;
    float len2 = dot(v, v);
    closed += max(dot(n, v) * inversesqrt(len2 + 1e-6) - 0.1, 0.0) * max(1.0 - len2 / (reach * reach), 0.0);
  }
  float s = clamp(1.0 - ao.y * 1.6 * closed / float(N), 0.0, 1.0);
  return mix(s, 1.0, smoothstep(60.0, 120.0, d));  // far: pixels too small to say
}

float blurred_shade() {  // 4 × 4 around, only from about the same depth
  float here = meters(texture(glow, uv).r), sum = 0.0, weight = 0.0;
  for (int i = 0; i < 4; i++)
    for (int k = 0; k < 4; k++) {
      vec2 q = uv + (vec2(i, k) - 1.5) * texel.xy;
      float w = max(1.0 - abs(meters(texture(glow, q).r) - here) / (0.1 * here), 0.0) + 1e-3;
      sum += texture(source, q).r * w, weight += w;
    }
  return sum / weight;
}

// Highlights bent under 1 (Khronos "PBR Neutral" shoulder, without its toe): below 0.76 nothing changes, so the
// look tuned until now stays; above, colors approach white slowly instead of clipping.
vec3 tone(vec3 c) {
  const float start = 0.76, d = 1.0 - start;
  float peak = bright(c);
  if (peak < start) return c;
  float top = 1.0 - d * d / (peak + d - start);
  c *= top / peak;
  float g = 1.0 - 1.0 / (0.15 * (peak - top) + 1.0);
  return mix(c, vec3(top), g);
}

// The world place seen at q (depth image), and the way from the eye through it.
vec3 way_at(vec2 q) {
  vec2 s = vec2(q.x * 2.0 - 1.0, 1.0 - q.y * 2.0) * view.xy;
  return normalize(cam_ahead.xyz + s.x * cam_right.xyz + s.y * cam_up.xyz);
}
vec3 world_at(vec2 q) {
  vec3 w = way_at(q);
  return eye.xyz + w * (meters(texture(depth_image, q).r) / dot(w, cam_ahead.xyz));
}

// What a puddle at 'p' mirrors along 'r': walks the ray on the screen until it passes behind what was drawn there;
// off the screen or into the sky: the sky that way. Fades at the screen's border.
vec3 mirrored(vec3 p, vec3 r) {
  float t = 0.25;
  for (int i = 0; i < 32; i++) {
    vec3 at = p + r * t;
    vec4 c = vp * vec4(at, 1.0);
    if (c.w <= 0.01) break;
    vec2 q = vec2(c.x / c.w * 0.5 + 0.5, 0.5 - c.y / c.w * 0.5);
    if (q.x < 0.0 || q.x > 1.0 || q.y < 0.0 || q.y > 1.0) break;
    float drawn = texture(depth_image, q).r, ray = dot(at - eye.xyz, cam_ahead.xyz);
    if (drawn < 0.99999) {
      float behind = ray - meters(drawn);
      if (behind > 0.0 && behind < 0.5 + t * 0.25) {
        vec2 border = min(q, 1.0 - q);
        return mix(sky_at(r), texture(source, q).rgb, smoothstep(0.0, 0.08, min(border.x, border.y)));
      }
    }
    t *= 1.18;
  }
  return sky_at(r);
}

// The scene with its puddles mirroring (wet ground): water by puddle(), the rest of the flat ground a little.
vec3 with_puddles(vec3 c) {
  float depth = texture(depth_image, uv).r;
  if (eye.w <= 0.0 || depth >= 0.99999) return c;
  vec3 p = world_at(uv);
  // Flat ground: the facing from points 3 pixels away on each side (nearer ones are too alike far off).
  vec2 t = 3.0 / vec2(textureSize(depth_image, 0));
  vec3 n = normalize(cross(world_at(uv + vec2(0.0, t.y)) - world_at(uv - vec2(0.0, t.y)), world_at(uv + vec2(t.x, 0.0)) - world_at(uv - vec2(t.x, 0.0))));
  if (n.y < 0.0) n = -n;
  float up = smoothstep(0.75, 0.9, n.y);
  if (up <= 0.0) return c;
  vec3 open = rain_open(rain_map, rain_vp, rain, p);
  float water = puddle(p.xz, eye.w, open.z) * up * open.x * open.y, damp = eye.w * up * open.y * 0.08;
  vec3 w = way_at(uv);
  float fres = 0.02 + 0.98 * pow(1.0 - max(-w.y, 0.0), 5.0);
  float k = water * mix(0.4, 1.0, fres) + damp * (1.0 - water) * fres;  // puddles shine more than real water: as the pictures
  if (k < 0.005) return c;
  return mix(c, mirrored(p, reflect(w, vec3(0.0, 1.0, 0.0))), min(k, 1.0));
}

// Sun shafts: from this pixel toward the sun on the screen, how much open sky lies on the way (the light the haze
// scatters around what stands against the sun). 0 when the sun is behind the eye.
vec3 shafts() {
  if (grade.y <= 0.0) return vec3(0.0);
  vec4 s = vp * vec4(eye.xyz + sun.xyz * 1000.0, 1.0);
  if (s.w <= 0.0) return vec3(0.0);
  vec2 at = vec2(s.x / s.w * 0.5 + 0.5, 0.5 - s.y / s.w * 0.5), step_ = (at - uv) / 40.0;
  float open = 0.0, weight = 1.0;
  vec2 q = uv + step_ * fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
  for (int i = 0; i < 40; i++, q += step_) {
    if (q.x < 0.0 || q.x > 1.0 || q.y < 0.0 || q.y > 1.0) break;
    open += step(0.99999, texture(depth_image, q).r) * weight;
    weight *= 0.97;
  }
  float near_sun = pow(max(dot(way_at(uv), sun.xyz), 0.0), 3.0);
  float low = 1.0 - 0.6 * smoothstep(0.2, 0.8, sun.y);  // stronger with the sun low
  return sun_color.rgb * (grade.y * open / 40.0 * near_sun * low * (sun.w + 0.15));
}

#include "beam.glsl"

void main() {
  if (how.x < 1.5) frag_color = vec4(down(), 1.0);
  else if (how.x < 2.5) frag_color = vec4(up() * (1.0 / 1.6), 1.0);  // each level adds: kept from growing too strong
  else if (how.x > 6.5) frag_color = vec4(smoothed(source, uv, texel.xy, how.y, how.z), 1.0);
  else if (how.x > 5.5) {
    vec2 q = vec2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0) * view.xy;
    frag_color = vec4(sky_at(normalize(cam_ahead.xyz + q.x * cam_right.xyz + q.y * cam_up.xyz)), 1.0);
  } else if (how.x > 4.5) frag_color = vec4(vec3(blurred_shade()), 1.0);
  else if (how.x > 3.5) frag_color = vec4(vec3(corner_shade()), 1.0);
  else {
    float s = ao.y > 0.0 ? texture(shade, uv).r : 1.0;
    vec3 c = with_puddles(texture(source, uv).rgb) * (s * how.w) + texture(glow, uv).rgb * how.z;
    c += (shafts() + beam()) * how.w;
    c = mix(vec3(dot(c, vec3(0.2126, 0.7152, 0.0722))), c, grade.x);
    frag_color = vec4(tone(max(c, vec3(0.0))), 1.0);
  }
}
