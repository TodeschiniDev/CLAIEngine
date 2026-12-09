#version 450
// Vertex: mesh position and normal. Per instance (one per object): model matrix columns and color.
// The view-projection matrix is a uniform (set 1, SDL_GPU rule).
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 m0;
layout(location = 3) in vec4 m1;
layout(location = 4) in vec4 m2;
layout(location = 5) in vec4 m3;
layout(location = 6) in vec4 inst_color;  // a = own glow (0 = only reflects light)
layout(location = 7) in vec3 vertex_color;  // from the model (white for the built-in shapes)
layout(location = 8) in vec2 uv;            // where in the mesh's texture
layout(set = 1, binding = 0) uniform SceneUniforms { mat4 vp; };
layout(location = 0) out vec3 world_normal;
layout(location = 1) out vec4 color_out;
layout(location = 2) out vec3 world_pos;
layout(location = 3) out vec2 uv_out;
void main() {
  mat4 model = mat4(m0, m1, m2, m3);
  vec4 wp = model * vec4(pos, 1.0);
  gl_Position = vp * wp;
  world_normal = mat3(model) * normal;
  color_out = vec4(inst_color.rgb * vertex_color, inst_color.a);
  world_pos = wp.xyz;
  uv_out = uv;
}
