"""REQ-04: broken versions of the MEZ City Kit window walls. Takes the original FBX, removes the glass and the
glazing bars (the cross of the frame: it would block the way through), adds glass shards on the edges of the outer
frame, exports with the same name + _Broken. Everything else (walls, frame, materials, UVs, pivot) stays as it was.
Usage: "C:\\Program Files\\blender-4.2.9-windows-x64\\blender.exe" -b --factory-startup --python tools/models/req04_broken_windows.py -- [folder]
Default folder: inbox/REQ-04 (originals read from its fonte/). Prints one line per piece."""
import os
import random
import sys

import bmesh
import bpy
from mathutils import Vector

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = args[0] if args else os.path.join(ROOT, "inbox", "REQ-04")
SRC = os.path.join(ROOT, "inbox", "REQ-04", "fonte")
PIECES = ["SM_Wall_Ext_Window_Concrete", "SM_Wall_Ext_Window", "SM_Wall_Ext_Window_Plaster"]
GLASS_MAT = "M_Props_Palette"   # the glass is a palette colour (constant UV) of this material
X0, X1, Z0, Z1 = 0.51, 1.49, 0.9, 2.19   # inner edges of the outer frame (world, Blender axes)
GLASS_Y = (-0.04, -0.02)                  # the two faces of the original glass


def shards(rng):
    """Jagged triangles stuck to the inner frame edges, tips up to 15 cm into the opening. Returns [(a, b, tip)] in (x, z)."""
    out = []
    edges = [((X0, Z0), (X0, Z1), (1, 0)), ((X1, Z0), (X1, Z1), (-1, 0)),
             ((X0, Z0), (X1, Z0), (0, 1)), ((X0, Z1), (X1, Z1), (0, -1))]
    for (ax, az), (bx, bz), (nx, nz) in edges:
        length = abs(bx - ax) + abs(bz - az)
        t = 0.0
        while t < length:
            w = rng.uniform(0.05, 0.16)
            t1 = min(t + w, length)
            depth = rng.uniform(0.03, 0.15) if rng.random() < 0.75 else 0.0  # some gaps: glass fell out there
            if depth:
                u0, u1 = t / length, t1 / length
                p0 = (ax + (bx - ax) * u0, az + (bz - az) * u0)
                p1 = (ax + (bx - ax) * u1, az + (bz - az) * u1)
                m = rng.uniform(0.25, 0.75)
                along = (p0[0] + (p1[0] - p0[0]) * m, p0[1] + (p1[1] - p0[1]) * m)
                out.append((p0, p1, (along[0] + nx * depth, along[1] + nz * depth)))
            t = t1
    return out


def build(name):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=os.path.join(SRC, name + ".fbx"))
    o = next(x for x in bpy.data.objects if x.type == "MESH")
    me = o.data
    glass_index = next(i for i, m in enumerate(me.materials) if m and m.name.startswith(GLASS_MAT))
    tris_before = sum(len(p.vertices) - 2 for p in me.polygons)
    to_world, to_local = o.matrix_world.copy(), o.matrix_world.inverted()
    bm = bmesh.new()
    bm.from_mesh(me)
    uv = bm.loops.layers.uv.active
    glass_uv = None
    doomed = []
    for f in bm.faces:
        ws = [to_world @ v.co for v in f.verts]
        xs, ys, zs = [w.x for w in ws], [w.y for w in ws], [w.z for w in ws]
        if f.material_index == glass_index:
            glass_uv = f.loops[0][uv].uv.copy()
            doomed.append(f)
        elif X0 - 0.02 < min(xs) and max(xs) < X1 + 0.02 and Z0 - 0.01 < min(zs) and max(zs) < Z1 + 0.02 and min(ys) > -0.06:
            doomed.append(f)  # glazing bars: inside the opening, in the glass plane
    removed_bars = len(doomed) - sum(1 for f in doomed if f.material_index == glass_index)
    bmesh.ops.delete(bm, geom=doomed, context="FACES")
    rng = random.Random(name)
    for p0, p1, tip in shards(rng):
        for y, facing in ((GLASS_Y[0], -1), (GLASS_Y[1], 1)):  # both faces, like the original glass (-Y outside)
            f = bm.faces.new([bm.verts.new(to_local @ Vector((x, y, z))) for x, z in (p0, tip, p1)])
            f.normal_update()
            if (to_world.to_3x3() @ f.normal).y * facing < 0:
                f.normal_flip()
            f.material_index = glass_index
            for lp in f.loops:
                lp[uv].uv = glass_uv
    bm.normal_update()
    bm.to_mesh(me)
    bm.free()
    o.name = me.name = name + "_Broken"
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + "_Broken.fbx"), use_selection=True, axis_forward="-Z",
                             axis_up="Y", add_leaf_bones=False, bake_anim=False, path_mode="STRIP", embed_textures=False)
    tris = sum(len(p.vertices) - 2 for p in me.polygons)
    print(f"{name}_Broken: {tris} triangulos (original {tris_before}); barras tiradas: {removed_bars} faces")


for piece in PIECES:
    if os.path.exists(os.path.join(SRC, piece + ".fbx")):
        build(piece)
