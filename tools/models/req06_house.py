"""REQ-06 proof: a 6 x 4 m house made only of kit pieces. Reports flicker between pieces, writes the .blend, the FBX and two photos.
blender -b --factory-startup --python tools/models/req06_house.py -- <folder of the kit> <output folder>"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import prop_kit as K
import req06_prefab as R
from mathutils import Vector

kit, out = [os.path.abspath(a) for a in sys.argv[sys.argv.index("--") + 1:][:2]]
places = []
W, D = 6, 4
sides = [(0, (0, 0, D), [R.wall_open, R.wall_door, R.wall_window]), (90, (W, 0, D), [R.wall, R.wall_open]),
         (180, (W, 0, 0), [R.wall, R.wall, R.wall_half, R.wall_half]), (-90, (0, 0, 0), [R.wall_window_broken, R.wall])]
for ry, (x0, _, z0), walls in sides:
    c, s = round(math.cos(math.radians(ry))), round(math.sin(math.radians(ry)))
    x = 0
    put = lambda fn, at, y: places.append((fn, (x0 + c * at, y, z0 - s * at), ry))
    for fn in walls:
        put(fn, x, 0)
        x += 1 if fn is R.wall_half else 2
    for k in range(int(x / 2)):
        put(R.foundation, 2 * k, 0), put(R.roof_edge, 2 * k, 3)
    put(R.corner3, x, 0), put(R.foundation_corner, x, 0), put(R.roof_edge_corner, x, 3)
for i in range(W // 2):
    for k in range(D // 2):
        places.append((R.floor, (2 * i, 0, 2 * k), 0))
        places.append((R.roof, (2 * i, 3, 2 * k), 0))
places.append((R.step, (2, -.40, D + .25), 0))
all_ = K.Piece()
bpy.ops.wm.read_factory_settings(use_empty=True)
for n, (fn, pos, ry) in enumerate(places):
    one = K.Piece()
    for p in (all_, one):
        with p.at(pos, ry=ry):
            fn(p)
    K.to_object(one, f"{n:02d}", kit)
bad = all_.overlaps()
print("CASA", len(places), "peças,", all_.tris(), "triangulos, sobrepostas:", len(bad), "| a vista:", sorted(set(all_.exposed(bad))))
sc = bpy.context.scene
w = bpy.data.worlds.new("W")
sc.world = w
w.use_nodes = True
next(n for n in w.node_tree.nodes if n.type == "BACKGROUND").inputs[0].default_value = (.45, .52, .6, 1)
sun = bpy.data.objects.new("Sol", bpy.data.lights.new("Sol", "SUN"))
sun.data.energy, sun.rotation_euler = 3, (math.radians(50), 0, math.radians(35))
cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
cam.data.lens = 32
for o in (sun, cam):
    sc.collection.objects.link(o)
bpy.ops.mesh.primitive_plane_add(size=60, location=(3, -2, -.4))
sc.camera, sc.render.engine = cam, "CYCLES"
sc.cycles.samples, sc.cycles.use_denoising = 32, True
sc.view_settings.view_transform = "Standard"
sc.render.resolution_x, sc.render.resolution_y = 1100, 700
for name, at, look in (("casinha_fora", (8.5, -12, 2.6), (3, -2, 1.3)), ("casinha_de_cima", (9, -11, 11), (3, -2, 1.2)),
                       ("casinha_dentro", (5.3, -.6, 1.7), (1.5, -3.2, 1.2))):
    cam.location = at
    cam.data.lens = 18 if "dentro" in name else 32
    cam.rotation_euler = (Vector(look) - Vector(at)).to_track_quat("-Z", "Y").to_euler()
    sc.render.filepath = os.path.join(out, name + ".png")
    bpy.ops.render.render(write_still=True)
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, "casinha_6x4.blend"))
