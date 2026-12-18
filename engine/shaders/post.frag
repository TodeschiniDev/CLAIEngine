#version 450
// After the scene (post_gpu.cpp). Steps:
// 0, 1 glow (bloom): halves down to small images (0 keeps only what passes 'threshold'); 2 back up, each added to the
//   one above, so bright points spread wide and soft.
// 4 shade in corners (ambient occlusion), half size: from the depth, how much of the half-space around each point is
//   closed by what is near (within ao.x meters); 5 blurs it, not across depth jumps.
// 3 final: scene × corner shade × exposure + glow, bright parts bent under 1 (no flat white), the rest as it was.
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 frag_color;
layout(set = 2, binding = 0) uniform sampler2D source;
layout(set = 2, binding = 1) uniform sampler2D glow;   // step 5: the depth
layout(set = 2, binding = 2) uniform sampler2D shade;  // step 3: the corner shade
layout(set = 3, binding = 0) uniform Post {
  vec4 how;    // step, threshold, bloom strength, exposure
  vec4 texel;  // source's pixel size (0 to 1)
  vec4 view;   // half the view's width and height at 1 m, near, far
  vec4 ao;     // reach (m), strength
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

// Meters from the eye, from the depth image (0 near to 1 far, as Mat4::perspective makes it).
float meters(float depth) { return view.z * view.w / (view.w - depth * (view.w - view.z)); }
// The point seen at q, in the eye's space (eye at 0, looking down -z).
vec3 point_at(sampler2D depth, vec2 q) {
  float d = meters(texture(depth, q).r);
  return vec3(vec2(q.x * 2.0 - 1.0, 1.0 - q.y * 2.0) * view.xy * d, -d);
}

float corner_shade() {
  float depth = texture(source, uv).r;
  if (depth >= 0.99999) return 1.0;  // the sky
  vec3 p = point_at(source, uv);
  vec2 t = texel.xy;  // the depth's pixel
  // The surface's facing, from the nearer neighbor on each side (no false facing across an edge).
  vec3 l = point_at(source, uv - vec2(t.x, 0)), r = point_at(source, uv + vec2(t.x, 0));
  vec3 u = point_at(source, uv - vec2(0, t.y)), w = point_at(source, uv + vec2(0, t.y));
  vec3 dx = abs(r.z - p.z) < abs(p.z - l.z) ? r - p : p - l, dy = abs(w.z - p.z) < abs(p.z - u.z) ? w - p : p - u;
  vec3 n = normalize(cross(dx, dy));
  if (dot(n, p) > 0.0) n = -n;
  float d = -p.z, reach = ao.x;
  vec2 radius = min(reach / (2.0 * view.xy * d), vec2(0.15));  // the reach on the image
  float turn = 6.2831853 * fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
  float closed = 0.0;
  const int N = 12;
  for (int i = 0; i < N; i++) {
    float f = (float(i) + 0.5) / float(N), a = float(i) * 2.39996 + turn;
    vec3 v = point_at(source, uv + vec2(cos(a), sin(a)) * radius * sqrt(f)) - p;
    float len2 = dot(v, v);
    closed += max(dot(n, v) * inversesqrt(len2 + 1e-6) - 0.1, 0.0) * max(1.0 - len2 / (reach * reach), 0.0);
  }
  float s = clamp(1.0 - ao.y * 1.6 * closed / float(N), 0.0, 1.0);
  return mix(s, 1.0, smoothstep(60.0, 120.0, d));  // far: pixels too small to say
}

float blurred_shade() {  // 4 × 4 around, only from about the same depth
  float here = meters(texture(glow, uv).r), sum = 0.0, weight = 0.0;
  for (int i = 0; i < 4; i++)
    for (int k = 0; k < 4; k++) {
      vec2 q = uv + (vec2(i, k) - 1.5) * texel.xy;
      float w = max(1.0 - abs(meters(texture(glow, q).r) - here) / (0.1 * here), 0.0) + 1e-3;
      sum += texture(source, q).r * w, weight += w;
    }
  return sum / weight;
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
  else if (how.x > 4.5) frag_color = vec4(vec3(blurred_shade()), 1.0);
  else if (how.x > 3.5) frag_color = vec4(vec3(corner_shade()), 1.0);
  else {
    float s = ao.y > 0.0 ? texture(shade, uv).r : 1.0;
    vec3 c = texture(source, uv).rgb * (s * how.w) + texture(glow, uv).rgb * how.z;
    frag_color = vec4(tone(max(c, vec3(0.0))), 1.0);
  }
}
