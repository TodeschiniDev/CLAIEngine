#version 450
// Skinned character: each vertex follows up to 4 bones. The bone matrices of every character drawn this
// frame are in one storage buffer (vertex storage buffers: set 0); 'first_bone' says where this one starts.
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in uvec4 joints;
layout(location = 4) in vec4 weights;
layout(std430, set = 0, binding = 0) readonly buffer Bones { mat4 bones[]; };
layout(set = 1, binding = 0) uniform Character { mat4 vp; mat4 model; uvec4 first_bone; vec4 tint; };
layout(location = 0) out vec3 world_normal;
layout(location = 1) out vec2 uv_out;
layout(location = 2) out vec3 world_pos;
layout(location = 3) out vec4 tint_out;
void main() {
  uint b = first_bone.x;
  mat4 skin = bones[b + joints.x] * weights.x + bones[b + joints.y] * weights.y + bones[b + joints.z] * weights.z +
              bones[b + joints.w] * weights.w;
  vec4 wp = model * (skin * vec4(pos, 1.0));
  gl_Position = vp * wp;
  world_normal = mat3(model) * mat3(skin) * normal;
  uv_out = uv;
  world_pos = wp.xyz;
  tint_out = tint;
}
