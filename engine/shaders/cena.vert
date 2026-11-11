#version 450
// Vertice: posicao e normal da malha; cor e matrizes por objeto (uniformes no set 1, regra do SDL_GPU).
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal;
layout(set = 1, binding = 0) uniform Uniformes { mat4 mvp; mat4 modelo; vec4 cor; };
layout(location = 0) out vec3 normal_mundo;
layout(location = 1) out vec3 cor_saida;
layout(location = 2) out vec3 pos_mundo;
void main() {
  gl_Position = mvp * vec4(pos, 1.0);
  normal_mundo = mat3(modelo) * normal;
  cor_saida = cor.rgb;
  pos_mundo = (modelo * vec4(pos, 1.0)).xyz;
}
