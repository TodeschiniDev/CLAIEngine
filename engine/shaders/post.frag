#version 450
// After the scene (post_gpu.cpp): the glow around bright things (bloom), then exposure and the tone curve.
// Bloom: halves down to small images (the first keeps only what passes 'threshold'), back up adding each to the one
// above, so bright points spread wide and soft. Final: scene × exposure + glow, bright parts bent under 1 (no flat
// white), the rest as it was.
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 frag_color;
layout(set = 2, binding = 0) uniform sampler2D source;
layout(set = 2, binding = 1) uniform sampler2D glow;
layout(set = 3, binding = 0) uniform Post {
  vec4 how;    // step (0 first down, 1 down, 2 up, 3 final), threshold, bloom strength, exposure
  vec4 texel;  // source's pixel size (0 to 1)
};

float bright(vec3 c) { return max(c.r, max(c.g, c.b)); }

vec3 down() {
  vec2 t = texel.xy;
  vec3 a = texture(source, uv + t * vec2(-1, -1)).rgb, b = texture(source, uv + t * vec2(1, -1)).rgb;
  vec3 c = texture(source, uv + t * vec2(-1, 1)).rgb, d = texture(source, uv + t * vec2(1, 1)).rgb;
  if (how.x > 0.5) return (a + b + c + d) * 0.25;
  // First step: each by 1/(1+brightness), so a lone bright pixel does not blink; then only what passes the threshold
  // (soft knee: starts a tenth below it).
  float wa = 1.0 / (1.0 + bright(a)), wb = 1.0 / (1.0 + bright(b)), wc = 1.0 / (1.0 + bright(c)), wd = 1.0 / (1.0 + bright(d));
  vec3 m = (a * wa + b * wb + c * wc + d * wd) / (wa + wb + wc + wd);
  float knee = how.y * 0.1, p = bright(m);
  float soft = clamp(p - how.y + knee, 0.0, 2.0 * knee);
  float keep = max(soft * soft / (4.0 * knee + 1e-4), p - how.y) / max(p, 1e-4);
  return m * keep;
}

vec3 up() {  // tent of 9 around: wide and soft
  vec2 t = texel.xy;
  vec3 s = texture(source, uv).rgb * 4.0;
  s += (texture(source, uv + vec2(t.x, 0)).rgb + texture(source, uv - vec2(t.x, 0)).rgb + texture(source, uv + vec2(0, t.y)).rgb +
        texture(source, uv - vec2(0, t.y)).rgb) * 2.0;
  s += texture(source, uv + t).rgb + texture(source, uv - t).rgb + texture(source, uv + vec2(t.x, -t.y)).rgb + texture(source, uv + vec2(-t.x, t.y)).rgb;
  return s / 16.0;
}

// Highlights bent under 1 (Khronos "PBR Neutral" shoulder, without its toe): below 0.76 nothing changes, so the
// look tuned until now stays; above, colors approach white slowly instead of clipping.
vec3 tone(vec3 c) {
  const float start = 0.76, d = 1.0 - start;
  float peak = bright(c);
  if (peak < start) return c;
  float top = 1.0 - d * d / (peak + d - start);
  c *= top / peak;
  float g = 1.0 - 1.0 / (0.15 * (peak - top) + 1.0);
  return mix(c, vec3(top), g);
}

void main() {
  if (how.x < 1.5) frag_color = vec4(down(), 1.0);
  else if (how.x < 2.5) frag_color = vec4(up() * (1.0 / 1.6), 1.0);  // each level adds: kept from growing too strong
  else {
    vec3 c = texture(source, uv).rgb * how.w + texture(glow, uv).rgb * how.z;
    frag_color = vec4(tone(max(c, vec3(0.0))), 1.0);
  }
}
