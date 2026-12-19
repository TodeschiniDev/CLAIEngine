// The beacon's beam seen in the haze, between the eye and what was drawn (post.frag, step 3).
vec3 beam() {
  if (beacon[2].w <= 0.0) return vec3(0.0);
  vec3 w = way_at(uv), to = beacon[0].xyz - eye.xyz;
  float far = min(meters(texture(depth_image, uv).r) / dot(w, cam_ahead.xyz), 250.0), reach = beacon[0].w;
  float middle = dot(to, w), off = dot(to, to) - middle * middle;
  if (off > reach * reach) return vec3(0.0);
  float half_way = sqrt(reach * reach - off), a = max(middle - half_way, 0.0), b = min(middle + half_way, far);
  if (b <= a) return vec3(0.0);
  // Places along the way by equal angles seen from the light: most of them near it, where the beam is thin.
  const int N = 48;
  float near = sqrt(off + 1e-4), from = atan((a - middle) / near), span = atan((b - middle) / near) - from;
  float jitter = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))), sum = 0.0;
  for (int i = 0; i < N; i++) {
    float s = near * tan(from + span * (float(i) + jitter) / float(N));
    vec3 d = eye.xyz + w * (middle + s) - beacon[0].xyz;
    float r = length(d), c = dot(d / max(r, 1e-3), beacon[1].xyz), fade = 1.0 - r / reach;
    sum += smoothstep(beacon[1].w, mix(beacon[1].w, 1.0, 0.6), c) * fade * fade / (1.0 + 0.004 * r * r) * (1.0 + 6.0 / (0.5 + r)) * (near * near + s * s);
  }
  return beacon[2].rgb * beacon[2].w * 0.02 * sum * span / (near * float(N));
}
