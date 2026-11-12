#version 450
// Luz: geral + "sol" de direcao fixa (como antes), ate 8 luzes pontuais, o feixe do farol e nevoa.
// Uniformes do fragmento no set 3 (regra do SDL_GPU). So vec4 (std140). Ver UniformesLuz em video.cpp.
layout(location = 0) in vec3 normal_mundo;
layout(location = 1) in vec4 cor;  // a = brilho proprio
layout(location = 2) in vec3 pos_mundo;
layout(location = 0) out vec4 saida;
layout(set = 3, binding = 0) uniform Luz {
  vec4 ceu;       // rgb
  vec4 geral;     // luz geral, sol, nevoa inicio, nevoa fim
  vec4 nevoa;     // rgb
  vec4 info;      // n pontos, tem farol
  vec4 olho;      // posicao da camera
  vec4 ponto[16]; // pares: (pos, alcance), (cor, intensidade)
  vec4 farol[3];  // (pos, alcance), (direcao, cos da abertura), (cor, intensidade)
  vec4 borda[2];  // por luz pontual: 0 = esmaece aos poucos; ex. 0.2 = forte ate os ultimos 20% do alcance
};
void main() {
  vec3 n = normalize(normal_mundo);
  float l = geral.x + geral.y * max(dot(n, normalize(vec3(0.4, 0.8, 0.6))), 0.0);
  vec3 luz = vec3(l);
  for (int i = 0; i < int(info.x); i++) {
    vec3 d = ponto[2 * i].xyz - pos_mundo;
    float dist = max(length(d), 0.001);
    float alc = ponto[2 * i].w, b = borda[i / 4][i % 4];
    float a = clamp(1.0 - dist / alc, 0.0, 1.0);
    float queda = a * a, face = 0.25 + 0.75 * max(dot(n, d / dist), 0.0);
    if (b > 0.0) {  // disco de luz de borda nitida (a zona que a luz "vale" fica visivel no chao)
      queda = 1.0 - smoothstep(alc * (1.0 - b), alc, dist);
      face = 0.55 + 0.45 * max(dot(n, d / dist), 0.0);
    }
    luz += ponto[2 * i + 1].rgb * ponto[2 * i + 1].w * queda * face;
  }
  if (info.y > 0.5) {
    vec3 d = pos_mundo - farol[0].xyz;
    float dist = max(length(d), 0.001);
    float cosang = dot(d / dist, farol[1].xyz);
    float feixe = smoothstep(farol[1].w, mix(farol[1].w, 1.0, 0.35), cosang);
    float a = clamp(1.0 - dist / farol[0].w, 0.0, 1.0);
    luz += farol[2].rgb * farol[2].w * feixe * a * (0.3 + 0.7 * max(dot(n, -d / dist), 0.0));
  }
  vec3 c = cor.rgb * mix(luz, vec3(1.0), cor.a);
  if (geral.w > geral.z) {
    float f = clamp((length(pos_mundo - olho.xyz) - geral.z) / (geral.w - geral.z), 0.0, 1.0);
    c = mix(c, nevoa.rgb, f);
  }
  saida = vec4(c, 1.0);
}
