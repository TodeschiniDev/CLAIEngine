#version 450
#extension GL_GOOGLE_include_directive : require
// Skinned character: color from its texture (fragment samplers: set 2) times the tint, lit like the scene.
layout(location = 0) in vec3 world_normal;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec3 world_pos;
layout(location = 3) in vec4 tint;
layout(location = 0) out vec4 frag_color;
layout(set = 2, binding = 0) uniform sampler2D albedo;
#include "lighting.glsl"
void main() { frag_color = vec4(shade(texture(albedo, uv).rgb * tint.rgb, tint.a, world_normal, world_pos), 1.0); }
