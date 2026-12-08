// Lighting shared by the scene shaders: general light + fixed "sun", up to 8 point lights, the beacon
// beam and fog. Fragment uniforms in set 3 (SDL_GPU rule). Only vec4 (std140). See LightUniforms in light_gpu.h.
layout(set = 3, binding = 0) uniform Light {
  vec4 sky;       // rgb
  vec4 master;    // general light, sun, fog start, fog end
  vec4 fog;       // rgb
  vec4 info;      // point light count, has beacon
  vec4 eye;       // camera position
  vec4 point_lights[16];  // pairs: (pos, range), (color, intensity)
  vec4 beacon[3];  // (pos, range), (direction, cos of the aperture), (color, intensity)
  vec4 edge[2];    // per point light: 0 = fades out slowly; e.g. 0.2 = strong up to the last 20% of the range
};

// Final color of a surface: base color lit (glow 1 = shines by itself), then the fog.
vec3 shade(vec3 base, float glow, vec3 normal, vec3 world_pos) {
  vec3 n = normalize(normal);
  float l = master.x + master.y * max(dot(n, normalize(vec3(0.4, 0.8, 0.6))), 0.0);
  vec3 light = vec3(l);
  for (int i = 0; i < int(info.x); i++) {
    vec3 d = point_lights[2 * i].xyz - world_pos;
    float dist = max(length(d), 0.001);
    float reach = point_lights[2 * i].w, b = edge[i / 4][i % 4];
    float a = clamp(1.0 - dist / reach, 0.0, 1.0);
    float falloff = a * a, face = 0.25 + 0.75 * max(dot(n, d / dist), 0.0);
    if (b > 0.0) {  // disc of light with a sharp edge (where the light "counts" is visible on the ground)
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
  vec3 c = base * mix(light, vec3(1.0), glow);
  if (master.w > master.z) {
    float f = clamp((length(world_pos - eye.xyz) - master.z) / (master.w - master.z), 0.0, 1.0);
    c = mix(c, fog.rgb, f);
  }
  return c;
}
