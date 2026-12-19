"""The character's body on the Y Bot skeleton: suit (folds baked from body_cloth.py), collar, gloves, boots. One mesh, one picture of 2048
(the engine draws a character with a single texture). Then tools/textures/body_textures.py paints it from the bakes.

    blender -b --factory-startup --python tools/models/hero_body.py -- <high.blend> <ybot.fbx> <out folder> [nobake]
"""
import math
import os
import sys

import bpy
from mathutils import Vector
from mathutils.kdtree import KDTree

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import body_parts as P  # noqa: E402
import body_shape as B  # noqa: E402

HIGH, YBOT, OUT = sys.argv[sys.argv.index("--") + 1:][:3]
SIDE = 2.0  # metres of cloth across the picture
SUIT_TRIS, BOOT_TRIS, HAND_TRIS = 8200, 900, 1500
# the suit unrolled: piece -> corner of its place in metres, radius the turn is measured with
PLACE = {"torso": (.01, .02, .165), "arm1": (1.09, .02, .080), "arm-1": (.0, 0, .080), "leg1": (.01, .83, .098), "leg-1": (.685, .83, .098)}
PLACE["arm-1"] = (1.37, .83, .080)

bpy.ops.wm.open_mainfile(filepath=HIGH)
scene = bpy.context.scene
high = bpy.data.objects["high"]
bpy.ops.import_scene.fbx(filepath=YBOT)
arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
for o in [o for o in bpy.data.objects if o.type == "MESH" and o != high]:
    bpy.data.objects.remove(o)
PRE = arm.data.bones[0].name.split(":")[0] + ":" if ":" in arm.data.bones[0].name else ""
bones = {b.name.replace(PRE, ""): (arm.matrix_world @ b.head_local, arm.matrix_world @ b.tail_local) for b in arm.data.bones}


def select(*objects):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objects:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objects[-1]


def paint(o, colour):
    layer = o.data.color_attributes.new("col", "FLOAT_COLOR", "POINT")
    for v in o.data.vertices:
        layer.data[v.index].color = [c / 255 for c in colour(v.co)] + [1]


def light(o, name, tris):
    """A copy with that many triangles."""
    c = o.copy()
    c.data = o.data.copy()
    c.name = name
    scene.collection.objects.link(c)
    B.apply(c, "TRIANGULATE")
    return B.apply(c, "DECIMATE", ratio=min(1, tris / len(c.data.polygons)))


def region(c):
    s = 1 if c.x > 0 else -1
    if c.z > 1.27 and abs(c.x) > .175 + max(0, 1.40 - c.z) * .25:
        return f"arm{s}"
    return f"leg{s}" if c.z < .835 else "torso"


def turn(name, q):
    """Angle round the piece (0 in the middle of its place, the seam at the back, under the arm or inside the leg) and how far along."""
    s = -1 if name.endswith("-1") else 1
    if name == "torso":
        return math.atan2(q.x, -(q.y - .015)), q.z - .80
    if name.startswith("arm"):
        return math.atan2(s * (q.y - .060), q.z - 1.434), abs(q.x) - .15
    return math.atan2(-(q.y - .006), s * (q.x - s * .096)), q.z - .15


def unroll(o):
    uv = o.data.uv_layers.new(name="UVMap").data
    for f in o.data.polygons:
        name = region(f.center)
        x0, y0, r = PLACE[name]
        mid = turn(name, f.center)[0]
        for k in f.loop_indices:
            a, along = turn(name, o.data.vertices[o.data.loops[k].vertex_index].co)
            a += 2 * math.pi * round((mid - a) / (2 * math.pi))
            uv[k].uv = ((x0 + r * math.pi + a * r) / SIDE, (y0 + along) / SIDE)


def islands(o, corner, scale):
    """Cut by angle and laid from `corner` (metres of the picture), `scale` times the suit's density."""
    select(o)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(70), island_margin=.012)
    bpy.ops.object.mode_set(mode="OBJECT")
    uv, me = o.data.uv_layers.active.data, o.data
    flat = sum(abs((uv[f.loop_indices[1]].uv - uv[f.loop_indices[0]].uv).cross(uv[f.loop_indices[2]].uv - uv[f.loop_indices[0]].uv)) / 2 for f in me.polygons)
    k = math.sqrt(sum(f.area for f in me.polygons) / flat) * scale
    for q in uv:
        q.uv = ((corner[0] + q.uv.x * k) / SIDE, (corner[1] + q.uv.y * k) / SIDE)
    print("LUGAR", o.name, round(k, 3), "m")


def strip(o, corner, long, tall):
    """Every strap (or buckle) on the same place of the picture: painted in body_textures.py, not baked."""
    uv = o.data.uv_layers.new(name="UVMap").data
    wide = Vector((0, 0, 1))
    for f in o.data.polygons:
        along = Vector((1, 0, 0)) if abs(f.center.x) > .24 and f.center.z > 1.3 else wide
        n = f.normal
        for c, k in enumerate(f.loop_indices):
            q = o.data.vertices[o.data.loops[k].vertex_index].co
            mid = f.center
            if o.name == "straps":  # the band's edge: across the strip; round it: along, 22 cm of webbing a face at most
                v = .5 + max(-.5, min(.5, (q - mid).dot(along) / (.047 if abs(mid.z - 1.003) < .03 else .026)))
                u = (.5 + (q - mid).dot(along.cross(n).normalized() if along.cross(n).length > .1 else along) / long)
            else:
                a = n.cross(wide if abs(n.z) < .9 else Vector((0, 1, 0))).normalized()
                u, v = .5 + (q - mid).dot(a) / .08, .5 + (q - mid).dot(n.cross(a)) / .08
            uv[k].uv = ((corner[0] + max(0, min(1, u)) * long) / SIDE, (corner[1] + v * tall) / SIDE)


# ---- shapes: high ones to bake from, light ones for the game
paint(high, lambda q: P.CLOTH)
suit = light(high, "suit", SUIT_TRIS)
unroll(suit)
boot_high = B.apply(B.apply(B.mesh("boot_high", P.boot()), "REMESH", mode="VOXEL", voxel_size=.0028), "SMOOTH", factor=.5, iterations=3)
paint(boot_high, P.boot_colour)
boot = light(boot_high, "boot", BOOT_TRIS)
hand_high = B.apply(B.apply(B.mesh("hand_high", P.hand(bones)), "REMESH", mode="VOXEL", voxel_size=.0021), "SMOOTH", factor=.5, iterations=4)
paint(hand_high, P.hand_colour(bones))
hand = light(hand_high, "hand", HAND_TRIS)
collar_high = B.apply(B.mesh("collar_high", [P.collar()]), "SUBSURF", levels=2)
paint(collar_high, lambda q: tuple(v * .9 for v in P.CLOTH))
collar = B.mesh("collar", [P.collar()])
straps, metal = B.mesh("straps", P.straps()[0]), B.mesh("metal", P.straps()[1])
strip(straps, (1.42, 1.555), .55, .05)
strip(metal, (1.43, 1.63), .06, .06)
select(metal, straps)
bpy.ops.object.join()
islands(boot, (.01, 1.55), .67)
islands(hand, (.47, 1.55), 1.10)
islands(collar, (.94, 1.55), .48)
lows, highs = [suit, boot, hand, collar], [high, boot_high, hand_high, collar_high]
for o in lows + highs:
    o.data.polygons.foreach_set("use_smooth", [True] * len(o.data.polygons))

# ---- the bakes: folds and edges (normal), dark corners (ao), colours
if sys.argv[-1] != "nobake":
    scene.render.engine = "CYCLES"
    flat = bpy.data.materials.new("flat")
    flat.use_nodes = True
    n = flat.node_tree.nodes
    n.clear()
    out, emit, col = n.new("ShaderNodeOutputMaterial"), n.new("ShaderNodeEmission"), n.new("ShaderNodeVertexColor")
    col.layer_name = "col"
    flat.node_tree.links.new(col.outputs[0], emit.inputs[0])
    flat.node_tree.links.new(emit.outputs[0], out.inputs[0])
    for o in highs:
        o.data.materials.clear()
        o.data.materials.append(flat)
    target = bpy.data.materials.new("target")
    target.use_nodes = True
    slot = target.node_tree.nodes.new("ShaderNodeTexImage")
    target.node_tree.nodes.active = slot
    for o in lows:
        o.data.materials.clear()
        o.data.materials.append(target)
    for kind, samples in (("NORMAL", 1), ("EMIT", 1), ("AO", 20)):
        size = 1024 if kind == "AO" else 2048
        im = slot.image = bpy.data.images.new(kind, size, size, float_buffer=False)
        im.colorspace_settings.name = "Non-Color"
        scene.cycles.samples = samples
        for i, (a, b) in enumerate(zip(highs, lows)):
            for o in highs + lows:
                o.hide_render = o not in (a, b)
            select(a, b)
            near = .022 if b == suit else .006
            bpy.ops.object.bake(type=kind, use_selected_to_active=True, cage_extrusion=near, max_ray_distance=near * 2.4, margin=8, use_clear=i == 0)
        im.filepath_raw, im.file_format = os.path.join(OUT, f"bake_{kind.lower()}.png"), "PNG"
        im.save()

# ---- the bones that carry each point
def weigh(o, rule):
    for v in o.data.vertices:
        for name, w in rule(v.co).items():
            g = o.vertex_groups.get(PRE + name) or o.vertex_groups.new(name=PRE + name)
            if w > .01:
                g.add([v.index], w, "REPLACE")


def ease(v, a, b):
    t = max(0, min(1, (v - a) / (b - a)))
    return t * t * (3 - 2 * t)


def near_bones(names, power=5):
    def rule(q):
        d = {}
        for n in names:
            a, b = bones[n]
            t = max(0, min(1, (q - a).dot(b - a) / (b - a).length_squared))
            d[n] = 1 / max(.002, (q - (a + (b - a) * t)).length) ** power
        best = sorted(d, key=d.get)[-3:]
        total = sum(d[n] for n in best)
        return {n: d[n] / total for n in best}
    return rule


def boot_rule(q):
    up, toe = ease(q.z, .085, .155), ease(-q.y, .10, .15)
    return {"LeftLeg": up, "LeftFoot": (1 - up) * (1 - toe), "LeftToeBase": (1 - up) * toe}


hand_names = [n for n in bones if n.startswith("LeftHand") and not n.endswith("4")] + ["LeftForeArm"]
weigh(boot, boot_rule)
weigh(hand, near_bones(hand_names))
weigh(collar, lambda q: {"Neck": ease(q.z, 1.46, 1.56) * .6, "Spine2": 1 - ease(q.z, 1.46, 1.56) * .6})


def mirrored(o):
    c = o.copy()
    c.data = o.data.copy()
    scene.collection.objects.link(c)
    for v in c.data.vertices:
        v.co.x = -v.co.x
    c.data.flip_normals()
    for g in c.vertex_groups:
        g.name = g.name.replace("Left", "Right")
    return c


sides = [mirrored(boot), mirrored(hand)]
for o in highs:
    bpy.data.objects.remove(o)
for b in arm.data.bones:  # fingers, toes and the head do not pull the suit
    b.use_deform = not any(k in b.name for k in ("Hand", "Toe", "Head", "Foot", "_End")) or b.name.endswith("Hand")
select(suit, arm)
bpy.ops.object.parent_set(type="ARMATURE_AUTO")
bare = [v for v in suit.data.vertices if sum(g.weight for g in v.groups) < .01]
print("PESO sem osso:", len(bare), "de", len(suit.data.vertices))
for b in arm.data.bones:
    b.use_deform = True
tree = KDTree(len(suit.data.vertices))  # the straps go with the cloth under them
for v in suit.data.vertices:
    tree.insert(v.co, v.index)
tree.balance()
hips = suit.vertex_groups.get(PRE + "Hips") or suit.vertex_groups.new(name=PRE + "Hips")
for v in suit.data.vertices:  # the belt is stiff: what it holds goes with the hips
    hold = max(0, min(1, 1.6 - abs(v.co.z - 1.003) / .035)) if abs(v.co.x) < .25 else 0
    if hold:
        for g in v.groups:
            g.weight *= 1 - hold
        hips.add([v.index], hold, "ADD")
names = {g.index: g.name.replace(PRE, "") for g in suit.vertex_groups}


def under(q):
    if abs(q.z - 1.003) < .035 and abs(q.x) < .25:
        return {"Hips": 1}
    out = {}
    for _, i, _ in tree.find_n(q, 6):
        for g in suit.data.vertices[i].groups:
            if names[g.group].startswith("Right" if q.x > 0 else "Left"):
                continue
            out[names[g.group]] = out.get(names[g.group], 0) + g.weight / 6
    return out


weigh(straps, under)
select(boot, hand, collar, straps, *sides, suit)
bpy.ops.object.join()
body = bpy.context.view_layer.objects.active
body.name = body.data.name = "SK_Hero"
with bpy.context.temp_override(object=body, active_object=body, selected_objects=[body]):
    bpy.ops.object.vertex_group_limit_total(limit=4)
    bpy.ops.object.vertex_group_normalize_all(lock_active=False)
mat = bpy.data.materials.new("M_Hero")
mat.use_nodes = True
path = os.path.join(OUT, "T_Hero.png")
if os.path.exists(path):
    t = mat.node_tree.nodes.new("ShaderNodeTexImage")
    t.image = bpy.data.images.load(path)
    mat.node_tree.links.new(t.outputs[0], next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED").inputs["Base Color"])
body.data.materials.clear()
body.data.materials.append(mat)
for f in body.data.polygons:
    f.material_index = 0
select(body, arm)
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, "SK_Hero.fbx"), use_selection=True, axis_forward="-Z", axis_up="Y", add_leaf_bones=False, bake_anim=False, path_mode="STRIP",
                         embed_textures=False, mesh_smooth_type="OFF")
print("PECA SK_Hero |", sum(len(f.vertices) - 2 for f in body.data.polygons), "triangulos")
