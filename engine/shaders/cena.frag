#version 450
// Luz de uma direcao fixa mais uma luz ambiente.
layout(location = 0) in vec3 normal_mundo;
layout(location = 1) in vec3 cor;
layout(location = 0) out vec4 saida;
void main() {
  vec3 luz = normalize(vec3(0.4, 0.8, 0.6));
  float l = 0.35 + 0.65 * max(dot(normalize(normal_mundo), luz), 0.0);
  saida = vec4(cor * l, 1.0);
}
