#version 450
// Vertice: posicao, normal e cor vindas do glTF. Uniformes no set 1 (regra do SDL_GPU para SPIR-V).
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 cor;
layout(set = 1, binding = 0) uniform Uniformes { mat4 mvp; mat4 modelo; };
layout(location = 0) out vec3 normal_mundo;
layout(location = 1) out vec3 cor_saida;
void main() {
  gl_Position = mvp * vec4(pos, 1.0);
  normal_mundo = mat3(modelo) * normal;
  cor_saida = cor;
}
