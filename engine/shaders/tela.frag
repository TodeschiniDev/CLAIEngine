#version 450
// A letra (ou a faixa branca, nas barras) vem do atlas como transparencia; a cor vem do vertice.
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 cor;
layout(set = 2, binding = 0) uniform sampler2D atlas;
layout(location = 0) out vec4 saida;
void main() {
  saida = vec4(cor.rgb, cor.a * texture(atlas, uv).r);
}
