"""The suit's folds: cloth simulation on body_shape.py (owner's idea, 19/12/2026). More cloth than the body needs, held where the sheet has
straps, so it piles up between them. About 50 s; the result is kept and hero_body.py bakes it.

    blender -b --factory-startup --python tools/models/body_cloth.py -- <out.blend>
"""
import os
import sys

import bpy
from mathutils import noise

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import body_shape as B  # noqa: E402

GROW, FRAMES = .085, 36  # how much more cloth, each way
bpy.ops.wm.read_factory_settings(use_empty=True)
core = B.apply(B.suit("core", .012), "DISPLACE", strength=-.010, mid_level=0)
core.modifiers.new("hit", "COLLISION")
core.collision.thickness_outer, core.collision.cloth_friction = .003, 8
cloth = B.suit("cloth", .0075)
pin, less = cloth.vertex_groups.new(name="pin"), cloth.vertex_groups.new(name="less")
for v in cloth.data.vertices:
    h, z, arm = B.held(v.co), v.co.z, abs(v.co.x) > .2
    pin.add([v.index], h, "REPLACE")
    calm = 0 if arm else .6 if .76 < z < 1.0 else .55 * max(0, min(1, (z - 1.25) / .1))  # hips and chest: less loose
    less.add([v.index], max(h, calm), "REPLACE")
    v.co += v.normal * (noise.noise(v.co * 9) * .005 * (1 - h))
m = cloth.modifiers.new("cloth", "CLOTH")
for k, v in dict(quality=5, mass=.25, tension_stiffness=15, compression_stiffness=15, shear_stiffness=4, bending_stiffness=4, air_damping=4, vertex_group_mass="pin",
                 pin_stiffness=1, shrink_min=-GROW, shrink_max=0, vertex_group_shrink="less").items():
    setattr(m.settings, k, v)
m.settings.effector_weights.gravity = .15
m.collision_settings.collision_quality, m.collision_settings.distance_min = 3, .003
scene = bpy.context.scene
scene.frame_end = m.point_cache.frame_end = FRAMES
for f in range(1, FRAMES + 1):
    scene.frame_set(f)
me = bpy.data.meshes.new_from_object(cloth.evaluated_get(bpy.context.evaluated_depsgraph_get()))
for o in (cloth, core):
    bpy.data.objects.remove(o)
high = bpy.data.objects.new("high", me)
scene.collection.objects.link(high)
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-1])
print("PANO", len(me.vertices), "pontos")
