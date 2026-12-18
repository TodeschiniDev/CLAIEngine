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
// Rain from above, in the rain's squares of the shadow map: the pieces seen from above; beside it, the ground alone.
// x: open ground, nothing at or over the point (puddles); y: nothing over it (damp; a roof's top too); z: how low the
// ground is against 3 m around (0 to 1: water gathers). Outside the squares: open, not low.
vec3 rain_open(sampler2DShadow map, mat4 vp, vec4 place, vec3 p) {
  if (place.w <= 0.0) return vec3(1.0, 1.0, 0.0);
  vec4 q = vp * vec4(p, 1.0);
  vec2 uv = vec2(q.x * 0.5 + 0.5, 0.5 - q.y * 0.5);
  if (uv.x <= 0.03 || uv.x >= 0.97 || uv.y <= 0.03 || uv.y >= 0.97) return vec3(1.0, 1.0, 0.0);
  vec2 at = vec2(uv.x * place.z, place.x + uv.y * place.y), side = vec2(place.z, 0.0), r = vec2(place.z, place.y) * 0.025;
  float higher = 0.0;  // the ground 3 m away on 4 sides, 16 cm or more over the point (the slack is 8 cm)
  for (int k = 0; k < 4; k++) {
    vec2 d = k == 0 ? vec2(r.x, 0.0) : k == 1 ? vec2(-r.x, 0.0) : k == 2 ? vec2(0.0, r.y) : vec2(0.0, -r.y);
    higher += 1.0 - texture(map, vec3(at + side + d, q.z - 2.0 * place.w));
  }
  return vec3(texture(map, vec3(at, q.z + place.w)), texture(map, vec3(at, q.z - place.w)), higher * 0.25);
}

// How much of the ground here is a puddle (0 to 1): wetter, more of it; lower than around, more.
float puddle(vec2 xz, float wet, float low) {
  if (wet <= 0.0) return 0.0;
  float n = noise3(vec3(xz * 0.11, 0.5)) * 0.7 + noise3(vec3(xz * 0.45, 3.5)) * 0.3;
  float level = wet * (0.65 + 0.15 * low);
  return 1.0 - smoothstep(level - 0.025, level + 0.025, n);
}
