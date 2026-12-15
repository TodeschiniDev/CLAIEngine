#version 450
// A picture on the screen (icon{}): its own colors times the vertex color (a tint and how see-through).
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 color;
layout(set = 2, binding = 0) uniform sampler2D picture;
layout(location = 0) out vec4 frag_color;
void main() { frag_color = texture(picture, uv) * color; }
