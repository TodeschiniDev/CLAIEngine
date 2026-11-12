#version 450
// Vertice: posicao e normal da malha; cor e matrizes por objeto (uniformes no set 1, regra do SDL_GPU).
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal;
layout(set = 1, binding = 0) uniform Uniformes { mat4 mvp; mat4 modelo; vec4 cor; };
layout(location = 0) out vec3 normal_mundo;
layout(location = 1) out vec4 cor_saida;  // a = brilho proprio (0 = so reflete a luz)
layout(location = 2) out vec3 pos_mundo;
void main() {
  gl_Position = mvp * vec4(pos, 1.0);
  normal_mundo = mat3(modelo) * normal;
  cor_saida = cor;
  pos_mundo = (modelo * vec4(pos, 1.0)).xyz;
}
