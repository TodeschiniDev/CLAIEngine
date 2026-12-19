// Shared by scene.frag and skinned.frag: they declare world_pos and the sampler relief before including it.
// The relief map bends the normal. Its frame (along u, along v) comes from how the position and the texture
// place change from pixel to pixel (no tangents in the meshes). The texture's rows go down (v grows down the
// image) and the map's green points up the image: green is turned around.
vec3 bumped(vec3 n, vec2 uv) {
  vec3 dp1 = dFdx(world_pos), dp2 = dFdy(world_pos);
  vec2 duv1 = dFdx(uv), duv2 = dFdy(uv);
  vec3 p2 = cross(dp2, n), p1 = cross(n, dp1);
  vec3 t = p2 * duv1.x + p1 * duv2.x, b = p2 * duv1.y + p1 * duv2.y;
  float size = max(dot(t, t), dot(b, b));
  if (size < 1e-20) return n;  // no texture place here: as it is
  vec3 m = texture(relief, uv).xyz * 2.0 - 1.0;
  m.y = -m.y;
  float k = inversesqrt(size) * (dot(n, cross(dp1, dp2)) < 0.0 ? -1.0 : 1.0);  // the screen may run either way up
  return normalize(mat3(t * k, b * k, n) * m);
}
