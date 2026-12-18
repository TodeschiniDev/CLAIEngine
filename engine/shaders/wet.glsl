// Noise and the puddles, shared by the scene (lighting.glsl) and the reflections after it (post.frag): both must see
// the water in the same places.
float hash3(vec3 p) { return fract(sin(dot(floor(p), vec3(12.9898, 78.233, 37.719))) * 43758.5453); }
float noise3(vec3 p) {
  vec3 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(mix(hash3(i), hash3(i + vec3(1, 0, 0)), f.x), mix(hash3(i + vec3(0, 1, 0)), hash3(i + vec3(1, 1, 0)), f.x), f.y),
             mix(mix(hash3(i + vec3(0, 0, 1)), hash3(i + vec3(1, 0, 1)), f.x), mix(hash3(i + vec3(0, 1, 1)), hash3(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
// Water on flat ground at this place: 0 dry, 1 puddle. wet: 0 dry weather, 1 after heavy rain (more and bigger).
float puddle(vec2 xz, float wet) {
  if (wet <= 0.0) return 0.0;
  float n = noise3(vec3(xz * 0.11, 0.5)) * 0.7 + noise3(vec3(xz * 0.45, 3.5)) * 0.3;
  float level = wet * 0.65;
  return 1.0 - smoothstep(level - 0.025, level + 0.025, n);
}
