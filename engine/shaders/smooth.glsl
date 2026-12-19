// Jagged edges smoothed on the finished picture (the idea of FXAA): where the brightness jumps, finds which way the edge runs
// and how far it goes to each side, and takes the color from a little across it: the stair becomes a slope.
float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }
float luma_at(sampler2D image, vec2 at) { return luma(textureLod(image, at, 0.0).rgb); }

vec3 soft_edge(sampler2D image, vec2 at, vec2 px) {
  vec3 here = textureLod(image, at, 0.0).rgb;
  float m = luma(here);
  float n = luma_at(image, at - vec2(0, px.y)), s = luma_at(image, at + vec2(0, px.y));
  float w = luma_at(image, at - vec2(px.x, 0)), e = luma_at(image, at + vec2(px.x, 0));
  float high = max(m, max(max(n, s), max(w, e))), low = min(m, min(min(n, s), min(w, e))), jump = high - low;
  if (jump < max(0.02, high * 0.1)) return here;
  float nw = luma_at(image, at - px), se = luma_at(image, at + px);
  float ne = luma_at(image, at + vec2(px.x, -px.y)), sw = luma_at(image, at + vec2(-px.x, px.y));
  // Does the edge run along x (level) or along y?
  float level = abs(nw + sw - 2.0 * w) + 2.0 * abs(n + s - 2.0 * m) + abs(ne + se - 2.0 * e);
  float upright = abs(nw + ne - 2.0 * n) + 2.0 * abs(w + e - 2.0 * m) + abs(sw + se - 2.0 * s);
  bool flat_ = level >= upright;
  float one = flat_ ? n : w, two = flat_ ? s : e, step_ = flat_ ? px.y : px.x;
  float g1 = abs(one - m), g2 = abs(two - m), slope = 0.25 * max(g1, g2);
  if (g1 >= g2) step_ = -step_;
  float edge = 0.5 * ((g1 >= g2 ? one : two) + m);
  // Along the edge, both ways, until it ends.
  vec2 walk = flat_ ? vec2(px.x, 0) : vec2(0, px.y), on = at + (flat_ ? vec2(0, step_ * 0.5) : vec2(step_ * 0.5, 0));
  vec2 p = on - walk, q = on + walk;
  float a = luma_at(image, p) - edge, b = luma_at(image, q) - edge;
  bool end_a = abs(a) >= slope, end_b = abs(b) >= slope;
  for (int i = 0; i < 10 && !(end_a && end_b); i++) {
    float go = i < 4 ? 1.0 : (i < 7 ? 2.0 : 4.0);
    if (!end_a) p -= walk * go, a = luma_at(image, p) - edge, end_a = abs(a) >= slope;
    if (!end_b) q += walk * go, b = luma_at(image, q) - edge, end_b = abs(b) >= slope;
  }
  float da = flat_ ? at.x - p.x : at.y - p.y, db = flat_ ? q.x - at.x : q.y - at.y;
  bool good = (da < db ? a < 0.0 : b < 0.0) != (m - edge < 0.0);
  float shift = good ? 0.5 - min(da, db) / (da + db) : 0.0;
  // Lone thin things (a bar, a blade of grass): softened by how much they stand out of all around.
  float around = (2.0 * (n + s + w + e) + nw + ne + sw + se) / 12.0, lone = smoothstep(0.0, 1.0, clamp(abs(around - m) / jump, 0.0, 1.0));
  shift = max(shift, lone * lone * 0.6);
  return textureLod(image, at + (flat_ ? vec2(0, shift * step_) : vec2(shift * step_, 0)), 0.0).rgb;
}

// 'larger': how many pixels of the picture fit in one of the screen (along a side).
vec3 smoothed(sampler2D image, vec2 at, vec2 px, float on, float larger) {
  if (larger < 1.01) return on > 0.0 ? soft_edge(image, at, px) : textureLod(image, at, 0.0).rgb;
  vec2 o = px * larger * 0.25;
  vec3 sum = vec3(0.0);
  for (int i = 0; i < 4; i++) {
    vec2 q = at + o * vec2(i % 2 * 2 - 1, i / 2 * 2 - 1);
    sum += on > 0.0 ? soft_edge(image, q, px) : textureLod(image, q, 0.0).rgb;
  }
  return sum * 0.25;
}
