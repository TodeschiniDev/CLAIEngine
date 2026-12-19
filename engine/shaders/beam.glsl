// The beacon's beam seen in the haze, between the eye and what was drawn (post.frag, step 3).
vec3 beam() {
  if (beacon[2].w <= 0.0) return vec3(0.0);
  vec3 w = way_at(uv), to = beacon[0].xyz - eye.xyz;
  float far = min(meters(texture(depth_image, uv).r) / dot(w, cam_ahead.xyz), 250.0), reach = beacon[0].w;
  float middle = dot(to, w), off = dot(to, to) - middle * middle;
  if (off > reach * reach) return vec3(0.0);
  float half_way = sqrt(reach * reach - off), a = max(middle - half_way, 0.0), b = min(middle + half_way, far);
  if (b <= a) return vec3(0.0);
  const int N = 48;
  float jitter = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))), sum = 0.0;
  for (int i = 0; i < N; i++) {
    vec3 d = eye.xyz + w * mix(a, b, (float(i) + jitter) / float(N)) - beacon[0].xyz;
    float r = length(d), c = dot(d / max(r, 1e-3), beacon[1].xyz), fade = 1.0 - r / reach;
    sum += smoothstep(beacon[1].w, mix(beacon[1].w, 1.0, 0.6), c) * fade * fade / (1.0 + 0.004 * r * r);
  }
  return beacon[2].rgb * beacon[2].w * 0.02 * sum * (b - a) / float(N);
}
