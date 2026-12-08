#version 450
// Luz: geral + "sol" de direcao fixa (como antes), ate 8 luzes pontuais, o feixe do farol e nevoa.
// Uniformes do fragmento no set 3 (regra do SDL_GPU). So vec4 (std140). Ver UniformesLuz em video.cpp.
layout(location = 0) in vec3 world_normal;
layout(location = 1) in vec4 color;  // a = brilho proprio
layout(location = 2) in vec3 world_pos;
layout(location = 0) out vec4 frag_color;
layout(set = 3, binding = 0) uniform Light {
  vec4 sky;       // rgb
  vec4 master;     // luz geral, sol, nevoa inicio, nevoa fim
  vec4 fog;     // rgb
  vec4 info;      // n pontos, tem farol
  vec4 eye;      // posicao da camera
  vec4 point_lights[16]; // pares: (pos, alcance), (cor, intensidade)
  vec4 beacon[3];  // (pos, alcance), (direcao, cos da abertura), (cor, intensidade)
  vec4 edge[2];  // por luz pontual: 0 = esmaece aos poucos; ex. 0.2 = forte ate os ultimos 20% do alcance
};
void main() {
  vec3 n = normalize(world_normal);
  float l = master.x + master.y * max(dot(n, normalize(vec3(0.4, 0.8, 0.6))), 0.0);
  vec3 light = vec3(l);
  for (int i = 0; i < int(info.x); i++) {
    vec3 d = point_lights[2 * i].xyz - world_pos;
    float dist = max(length(d), 0.001);
    float reach = point_lights[2 * i].w, b = edge[i / 4][i % 4];
    float a = clamp(1.0 - dist / reach, 0.0, 1.0);
    float falloff = a * a, face = 0.25 + 0.75 * max(dot(n, d / dist), 0.0);
    if (b > 0.0) {  // disco de luz de borda nitida (a zona que a luz "vale" fica visivel no chao)
      falloff = 1.0 - smoothstep(reach * (1.0 - b), reach, dist);
      face = 0.55 + 0.45 * max(dot(n, d / dist), 0.0);
    }
    light += point_lights[2 * i + 1].rgb * point_lights[2 * i + 1].w * falloff * face;
  }
  if (info.y > 0.5) {
    vec3 d = world_pos - beacon[0].xyz;
    float dist = max(length(d), 0.001);
    float cosang = dot(d / dist, beacon[1].xyz);
    float beam = smoothstep(beacon[1].w, mix(beacon[1].w, 1.0, 0.35), cosang);
    float a = clamp(1.0 - dist / beacon[0].w, 0.0, 1.0);
    light += beacon[2].rgb * beacon[2].w * beam * a * (0.3 + 0.7 * max(dot(n, -d / dist), 0.0));
  }
  vec3 c = color.rgb * mix(light, vec3(1.0), color.a);
  if (master.w > master.z) {
    float f = clamp((length(world_pos - eye.xyz) - master.z) / (master.w - master.z), 0.0, 1.0);
    c = mix(c, fog.rgb, f);
  }
  frag_color = vec4(c, 1.0);
}
