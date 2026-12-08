#version 450
// Vertice: posicao e normal da malha; cor e matrizes por objeto (uniformes no set 1, regra do SDL_GPU).
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal;
layout(set = 1, binding = 0) uniform Uniforms { mat4 mvp; mat4 model; vec4 color; };
layout(location = 0) out vec3 world_normal;
layout(location = 1) out vec4 color_out;  // a = brilho proprio (0 = so reflete a luz)
layout(location = 2) out vec3 world_pos;
void main() {
  gl_Position = mvp * vec4(pos, 1.0);
  world_normal = mat3(model) * normal;
  color_out = color;
  world_pos = (model * vec4(pos, 1.0)).xyz;
}
