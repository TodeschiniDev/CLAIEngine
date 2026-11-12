#version 450
// Texto e barras por cima da cena: posicao em pixels (canto de cima a esquerda), coordenada no atlas, cor.
layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 cor;
layout(set = 1, binding = 0) uniform Tela { vec2 tamanho; };
layout(location = 0) out vec2 uv_saida;
layout(location = 1) out vec4 cor_saida;
void main() {
  gl_Position = vec4(pos.x / tamanho.x * 2.0 - 1.0, 1.0 - pos.y / tamanho.y * 2.0, 0.0, 1.0);  // y da placa cresce para cima
  uv_saida = uv;
  cor_saida = cor;
}
