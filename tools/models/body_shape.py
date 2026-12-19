"""Measures of the character's suit, on the Y Bot skeleton (T-pose; Blender axes: x side, -y front, z up, metres), read off
tools/models/sheets/body.json (0.0029 m a pixel). Runs inside Blender; hero_body.py builds from it."""
import math

import bpy
from mathutils import Vector

# height, half width, half depth, middle across, middle in depth
TORSO = [(.84, .10, .085, 0, .015), (.88, .155, .125, 0, .015), (.94, .176, .135, 0, .015), (1.00, .172, .13, 0, .01), (1.06, .165, .123, 0, .005), (1.14, .168, .123, 0, .008),
         (1.24, .183, .133, 0, .012), (1.32, .195, .138, 0, .018), (1.40, .185, .125, 0, .028), (1.455, .135, .095, 0, .033), (1.50, .080, .074, 0, .032), (1.56, .066, .066, 0, .025)]
LEG = [(.95, .085, .11, .088, .012), (.88, .098, .122, .098, .012), (.80, .094, .115, .105, .008), (.70, .089, .106, .102, .004), (.60, .082, .094, .096, .002), (.525, .076, .085, .095, 0),
       (.43, .077, .084, .094, .014), (.33, .074, .080, .093, .022), (.24, .064, .069, .092, .026), (.17, .052, .057, .091, .026)]
# along the arm: x, half depth, half height, depth, height
ARM = [(.05, .060, .050, .035, 1.440), (.12, .078, .070, .045, 1.432), (.19, .080, .082, .055, 1.430), (.25, .077, .080, .060, 1.432), (.33, .071, .073, .062, 1.435), (.41, .065, .066, .062, 1.436),
       (.47, .063, .063, .062, 1.436), (.55, .063, .062, .062, 1.436), (.64, .054, .053, .062, 1.436), (.72, .043, .042, .062, 1.436), (.75, .039, .038, .062, 1.436)]
# where belts and straps hold the cloth down (height on torso and legs, x on the arms), and half the band's width
HELD_Z = [(1.53, .04), (1.003, .028), (.745, .014), (.665, .014), (.565, .010), (.465, .012), (.355, .012), (.235, .012), (.17, .03)]
HELD_X = [(.335, .012), (.405, .010), (.555, .010), (.68, .010), (.75, .035)]


def eased(table, n):
    """More rings between those of a table, along a smooth curve."""
    out = []
    for i in range(len(table) - 1):
        p = [table[max(0, min(len(table) - 1, i + k))] for k in (-1, 0, 1, 2)]
        for j in range(n):
            t = j / n
            out.append([.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3) for a, b, c, d in zip(*p)])
    return out + [list(table[-1])]


def rounded(t, power=2.3):
    c, s = math.cos(t), math.sin(t)
    return math.copysign(abs(c) ** (2 / power), c), math.copysign(abs(s) ** (2 / power), s)


def tube(rings):
    n = len(rings[0])
    vs = [q for r in rings for q in r]
    fs = [(k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i) for k in range(len(rings) - 1) for i in range(n)]
    return vs, fs + [tuple(range(n))[::-1], tuple(range(len(vs) - n, len(vs)))]


def upright(table, s=1, seg=40):
    return tube([[Vector((s * (cx + a * c), cy + b * d, z)) for c, d in (rounded(2 * math.pi * i / seg) for i in range(seg))] for z, a, b, cx, cy in eased(table, 4)])


def sideways(table, s=1, seg=32):
    return tube([[Vector((s * x, cy + b * c, cz + h * d)) for c, d in (rounded(2 * math.pi * i / seg, 2.1) for i in range(seg))] for x, b, h, cy, cz in eased(table, 4)])


def mesh(name, parts):
    vs, fs = [], []
    for v, f in parts:
        fs += [tuple(i + len(vs) for i in q) for q in f]
        vs += v
    me = bpy.data.meshes.new(name)
    me.from_pydata(vs, [], fs)
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o
    o.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    o.select_set(False)
    return o


def apply(o, kind, **kw):
    m = o.modifiers.new(kind, kind)
    for k, v in kw.items():
        setattr(m, k, v)
    with bpy.context.temp_override(object=o, active_object=o, selected_objects=[o]):
        bpy.ops.object.modifier_apply(modifier=m.name)
    return o


def suit(name, voxel, smooth=14):
    """Torso, arms and legs as one skin."""
    o = mesh(name, [upright(TORSO)] + [f(t, s) for s in (1, -1) for f, t in ((upright, LEG), (sideways, ARM))])
    apply(o, "REMESH", mode="VOXEL", voxel_size=voxel)
    return apply(o, "SMOOTH", factor=.5, iterations=smooth)


def held(co):
    """1 where a strap or a seam holds the cloth, 0 where it is free."""
    if co.z > 1.35 and abs(co.x) > .10:
        table, v = HELD_X, abs(co.x)
    else:
        table, v = HELD_Z, co.z
    return max(max(0, min(1, (half + .006 - abs(v - at)) / .006)) for at, half in table)
