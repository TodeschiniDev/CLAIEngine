#version 450
#extension GL_GOOGLE_include_directive : require
// Skinned character: color from its texture (fragment samplers: set 2) times the tint, lit like the scene,
// with its relief and shine maps when it has them (as scene.frag).
layout(location = 0) in vec3 world_normal;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec3 world_pos;
layout(location = 3) in vec4 tint;
layout(location = 0) out vec4 frag_color;
layout(set = 2, binding = 0) uniform sampler2D albedo;
#include "lighting.glsl"
layout(set = 2, binding = 2) uniform sampler2D relief;
layout(set = 2, binding = 3) uniform sampler2D roughness;
layout(set = 3, binding = 1) uniform Material { vec4 material; };  // x: 1 = has a relief map; y: 1 = has a shine map
#include "relief.glsl"
void main() {
  vec3 n = normalize(world_normal);
  if (material.x > 0.5) flat_way = n, n = bumped(n, uv);
  float rough = material.y > 0.5 ? texture(roughness, uv).r : -1.0;
  frag_color = vec4(shade_rough(texture(albedo, uv).rgb * tint.rgb, tint.a, n, world_pos, rough), 1.0);
}
