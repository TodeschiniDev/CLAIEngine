"""Small helpers to build game props in Blender from code (run inside Blender: blender -b --python ...).
Blender is Z up; exported FBX is Y up with Blender +Y becoming the engine's -Z (the "front" of signs and lights).
UVs are box-projected in metres / tile, so tiled textures keep their real size on every piece."""
import math
import os

import bmesh
import bpy
from mathutils import Vector

TEXDIR = "."
_mats = {}
_parts = []
TILE = {}      # material name -> metres covered by its texture
UV_FN = {}     # material name -> function(face centre, normal, vertex co) -> (u, v), for mapped (not tiled) faces


def reset(texdir):
    global TEXDIR
    TEXDIR = texdir
    bpy.ops.wm.read_factory_settings(use_empty=True)
    _mats.clear()
    _parts.clear()


def mat(name, tex=None, color=(0.8, 0.8, 0.8), tile=1.0):
    """Material with a colour texture (next to the FBX) or, without one, a plain colour (sRGB 0..1 as the engine shows it)."""
    if name in _mats:
        return _mats[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = (*color, 1)
    if tex:
        n = m.node_tree.nodes.new("ShaderNodeTexImage")
        n.image = bpy.data.images.load(os.path.join(TEXDIR, tex + ".png"))
        m.node_tree.links.new(n.outputs["Color"], bsdf.inputs["Base Color"])
    _mats[name] = m
    TILE[name] = tile
    return m


def _add(o, m, smooth):
    o.data.materials.append(m)
    o["smooth"] = smooth
    _parts.append(o)
    return o


def box(size, centre, m, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=centre, rotation=rot)
    o = bpy.context.object
    o.scale = size
    return _add(o, m, False)


def cyl(p0, p1, r, m, seg=16, r2=None, caps=True):
    """Cylinder (or cone, with r2) from point p0 to point p1."""
    p0, p1 = Vector(p0), Vector(p1)
    d = p1 - p0
    bpy.ops.mesh.primitive_cone_add(vertices=seg, radius1=r, radius2=r if r2 is None else r2, depth=d.length,
                                    location=(p0 + p1) / 2, end_fill_type="NGON" if caps else "NOTHING")
    o = bpy.context.object
    o.rotation_mode = "QUATERNION"
    o.rotation_quaternion = d.to_track_quat("Z", "Y")
    return _add(o, m, True)


def finish(name, out_dir):
    """Join the parts, apply transforms, smooth round parts, make UVs, export <name>.fbx. Returns triangles."""
    for o in _parts:
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        for p in o.data.polygons:
            p.use_smooth = bool(o["smooth"])
    bpy.ops.object.join()
    o = bpy.context.object
    o.name = name
    o.data.name = name
    if any(p.use_smooth for p in o.data.polygons):
        bpy.ops.object.shade_smooth_by_angle(angle=math.radians(40), keep_sharp_edges=True)
    _uv(o)
    bpy.ops.export_scene.fbx(filepath=os.path.join(out_dir, name + ".fbx"), use_selection=True, axis_forward="-Z",
                             axis_up="Y", apply_scale_options="FBX_SCALE_UNITS", add_leaf_bones=False, bake_anim=False,
                             path_mode="STRIP", embed_textures=False)
    tris = sum(len(p.vertices) - 2 for p in o.data.polygons)
    bpy.ops.object.delete()
    _parts.clear()
    return tris


def _uv(o):
    bm = bmesh.new()
    bm.from_mesh(o.data)
    for old in list(bm.loops.layers.uv.values()):  # the primitives bring their own UVs: the engine would read those
        bm.loops.layers.uv.remove(old)
    uv = bm.loops.layers.uv.new("UVMap")
    names = [m.name for m in o.data.materials]
    for f in bm.faces:
        mname = names[f.material_index]
        n = f.normal
        for lp in f.loops:
            co = lp.vert.co
            if mname in UV_FN and UV_FN[mname](f.calc_center_median(), n) is not None:
                lp[uv].uv = UV_FN[mname](co, n)
                continue
            t = TILE.get(mname, 1.0)
            ax = max(range(3), key=lambda i: abs(n[i]))
            a, b = [(1, 2), (0, 2), (0, 1)][ax]
            lp[uv].uv = (co[a] / t, co[b] / t)
    bm.to_mesh(o.data)
    bm.free()
