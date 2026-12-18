#version 450
#extension GL_GOOGLE_include_directive : require
// Scene objects: color per object, times the vertex color, times the mesh's texture (white when it has none),
// lit by lighting.glsl.
layout(location = 0) in vec3 world_normal;
layout(location = 1) in vec4 color;  // a = own glow (-1: no glow, with height lines; +100: cut)
layout(location = 2) in vec3 world_pos;
layout(location = 3) in vec2 uv;
layout(set = 2, binding = 0) uniform sampler2D tex;
layout(location = 0) out vec4 frag_color;
#include "lighting.glsl"
layout(set = 2, binding = 2) uniform sampler2D relief;  // the mesh's _N map (OpenGL: green up)
layout(set = 2, binding = 3) uniform sampler2D roughness;  // the mesh's _R map (red: 0 smooth, 1 rough)
layout(set = 3, binding = 1) uniform Material { vec4 material; };  // x: 1 = has a relief map; y: 1 = has _R

// The relief map bends the normal. Its frame (along u, along v) comes from how the position and the texture
// place change from pixel to pixel (no tangents in the meshes). The texture's rows go down (v grows down the
// image) and the map's green points up the image: green is turned around.
vec3 bumped(vec3 n) {
  vec3 dp1 = dFdx(world_pos), dp2 = dFdy(world_pos);
  vec2 duv1 = dFdx(uv), duv2 = dFdy(uv);
  vec3 p2 = cross(dp2, n), p1 = cross(n, dp1);
  vec3 t = p2 * duv1.x + p1 * duv2.x, b = p2 * duv1.y + p1 * duv2.y;
  float size = max(dot(t, t), dot(b, b));
  if (size < 1e-20) return n;  // no texture place here: as it is
  vec3 m = texture(relief, uv).xyz * 2.0 - 1.0;
  m.y = -m.y;
  float k = inversesqrt(size) * (dot(n, cross(dp1, dp2)) < 0.0 ? -1.0 : 1.0);  // the screen may run either way up
  return normalize(mat3(t * k, b * k, n) * m);
}

// A piece between the eye and the character opens around it: an ellipse as seen from the eye, with a grainy border
// (no blending: the order of drawing does not matter). True = this pixel is in the opening.
bool opened() {
  vec3 ahead = normalize(cut_at.xyz - eye.xyz), p = world_pos - eye.xyz;
  float far = dot(cut_at.xyz - eye.xyz, ahead), here = dot(p, ahead);
  if (here < 0.01) return true;  // beside the eye
  vec3 off = p * (far / here) - ahead * far;  // where this pixel's line passes the character
  vec3 side = normalize(vec3(-ahead.z, 0.0, ahead.x)), up = cross(side, ahead);
  float d = length(vec2(dot(off, side) / cut_size.x, dot(off, up) / cut_size.y));
  float open = cut_at.w * (1.0 - smoothstep(0.6, 1.0, d)) * smoothstep(0.0, 0.2, far - here);
  return fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) < open * 1.04 - 0.02;  // no stray dots at either end
}

// Height lines on the ground: one per 'step' meters, 'wide' pixels; gone where they would touch each other (far,
// or a cliff) and where the ground is flat (a whole yard exactly at 12 m is not a line).
float height_line(float h, float per_pixel, float slope, float step, float wide) {
  h -= 0.5;  // flat places are made at whole meters: their edges would be nothing but line
  float off = abs(fract(h / step + 0.5) - 0.5) * step / max(per_pixel, 1e-6);  // pixels to the nearest line
  return (1.0 - smoothstep(wide * 0.5, wide * 0.5 + 1.0, off)) * smoothstep(3.0, 9.0, step / max(per_pixel, 1e-6)) * smoothstep(0.008, 0.02, slope);
}

// The lines' color by height over the sea, cold to hot (the same in the editor's legend: editor_ui_bar.cpp, HEIGHTS).
vec3 height_color(float h) {
  vec3 c = mix(vec3(0.30, 0.60, 1.0), vec3(0.35, 0.85, 0.40), clamp(h / 25.0, 0.0, 1.0));
  c = mix(c, vec3(1.0, 0.90, 0.25), clamp((h - 25.0) / 25.0, 0.0, 1.0));
  c = mix(c, vec3(1.0, 0.55, 0.15), clamp((h - 50.0) / 25.0, 0.0, 1.0));
  c = mix(c, vec3(1.0, 0.20, 0.15), clamp((h - 75.0) / 25.0, 0.0, 1.0));
  return mix(c, vec3(0.80, 0.35, 1.0), clamp((h - 100.0) / 50.0, 0.0, 1.0));
}

void main() {
  float per_pixel = fwidth(world_pos.y);
  bool cut = color.a > 50.0;
  if (cut && cut_at.w > 0.0 && opened()) discard;
  vec3 n = normalize(world_normal);
  if (material.x > 0.5) n = bumped(n);
  float rough = material.y > 0.5 ? texture(roughness, uv).r : -1.0;
  frag_color = vec4(shade_rough(color.rgb * texture(tex, uv).rgb, cut ? color.a - 100.0 : max(color.a, 0.0), n, world_pos, rough), 1.0);
  if (color.a < -0.5) {
    float slope = length(normalize(world_normal).xz);
    frag_color.rgb = mix(frag_color.rgb, vec3(0.95), 0.2 * height_line(world_pos.y, per_pixel, slope, 1.0, 1.0));
    vec3 tone = height_color(world_pos.y);
    frag_color.rgb = mix(frag_color.rgb, tone, 0.75 * height_line(world_pos.y, per_pixel, slope, 5.0, 1.5));
    frag_color.rgb = mix(frag_color.rgb, tone, height_line(world_pos.y, per_pixel, slope, 25.0, 4.0));  // the marks
  }
}
