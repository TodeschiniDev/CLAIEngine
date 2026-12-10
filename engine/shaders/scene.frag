#version 450
#extension GL_GOOGLE_include_directive : require
// Scene objects: color per object, times the vertex color, times the mesh's texture (white when it has none),
// lit by lighting.glsl.
layout(location = 0) in vec3 world_normal;
layout(location = 1) in vec4 color;  // a = own glow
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

void main() {
  vec3 n = normalize(world_normal);
  if (material.x > 0.5) n = bumped(n);
  float rough = material.y > 0.5 ? texture(roughness, uv).r : -1.0;
  frag_color = vec4(shade_rough(color.rgb * texture(tex, uv).rgb, color.a, n, world_pos, rough), 1.0);
}
