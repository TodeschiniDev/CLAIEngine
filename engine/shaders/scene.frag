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
void main() { frag_color = vec4(shade(color.rgb * texture(tex, uv).rgb, color.a, world_normal, world_pos), 1.0); }
