#version 450
// See-through shapes in the world (Overlay::veil): position in meters, color with transparency.
layout(location = 0) in vec3 pos;
layout(location = 1) in vec4 color;
layout(set = 1, binding = 0) uniform VeilUniforms { mat4 vp; };
layout(location = 0) out vec4 color_out;
void main() {
  gl_Position = vp * vec4(pos, 1.0);
  color_out = color;
}
