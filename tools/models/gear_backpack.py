"""The character's backpack (inbox/proposta-de-personagem; owner 19/12/2026: no lights, nothing that calls attention).

    blender -b --factory-startup --python tools/models/gear_backpack.py -- <assets/gear> <assets/player/ybot.fbx>

Worn gear is made on the character itself, standing as in its file (metres, feet at 0, front +z): no offsets anywhere. The straps
are laid on the body by rays, so another body (another file) only needs this run again.
"""
import math
import os
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gear_mats import MET, POL, RUB, WEB  # noqa: E402
from prop_kit import Piece, export  # noqa: E402

OUT, BODY = sys.argv[sys.argv.index("--") + 1:][:2]

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=BODY)
vs, fs = [], []
for o in bpy.data.objects:
    if o.type == "MESH":
        n = len(vs)
        vs += [Vector((q.x, q.z, -q.y)) for q in (o.matrix_world @ v.co for v in o.data.vertices)]
        fs += [[n + i for i in f.vertices] for f in o.data.polygons]
body = BVHTree.FromPolygons(vs, fs)
p = Piece()


def skin(middle, way, far):
    """The body's outside, seen from `far` metres out along `way`."""
    way = Vector(way).normalized()
    hit = body.ray_cast(Vector(middle) + way * far, -way, far)
    return hit[0] if hit[0] else Vector(middle) + way * .05


def evened(path, times=3):
    for _ in range(times):
        path = [path[0]] + [(a + b * 2 + c) / 4 for a, b, c in zip(path, path[1:], path[2:])] + [path[-1]]
    return path


def lifted(path, middle, wide):
    """The path with more points, each one out of the body over the strap's whole width."""
    path = [q for a, b in zip(path, path[1:]) for q in (a, (a + b) / 2)] + [path[-1]]
    done = []
    for i, q in enumerate(path):
        along = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
        out = q - Vector(middle(q))
        out = (out - along * out.dot(along)).normalized()
        side, more = along.cross(out), 0
        for s in (-.5, 0, .5):
            hit = body.ray_cast(q + side * wide * s + out * .04, -out, .04)
            if hit[0]:
                more = max(more, .04 - hit[3])
        done.append(q + out * more)
    return done


def ribbon(path, middle, wide, low, high, mt):
    """A strap along `path`, `low` to `high` metres off it, away from `middle` (a function of the point)."""
    rings = []
    for i, q in enumerate(path):
        along = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
        out = q - Vector(middle(q))
        out = (out - along * out.dot(along)).normalized()
        side = along.cross(out)
        rings.append([q + side * wide / 2 * s + out * h for s, h in ((-1, low), (-1, high), (1, high), (1, low))])
    p.loft(rings, mt)


def plate(pts, z0, z1, edge, mt, inset=.9):
    """A raised plate: outline in x, y; from z0 out to z1, the last `edge` metres chamfered."""
    cx, cy = sum(q[0] for q in pts) / len(pts), sum(q[1] for q in pts) / len(pts)
    ring = lambda z, k: [(cx + (x - cx) * k, cy + (y - cy) * k, z) for x, y in pts]
    p.loft([ring(z0, 1), ring(z1 + edge, 1), ring(z1, inset)], mt)


def both(pts):
    """Right side bottom to top -> the whole outline."""
    return pts + [(-x, y) for x, y in reversed(pts)]


# the shell: padded back, body, rounded outside
side = both([(.080, 1.11), (.112, 1.14), (.116, 1.225), (.100, 1.27), (.100, 1.33), (.118, 1.385), (.118, 1.45), (.088, 1.485)])
ring = lambda z, k: [(x * k, 1.30 + (y - 1.30) * k, z) for x, y in side]
p.loft([ring(-.128, .92), ring(-.142, .92)], RUB)
p.loft([ring(-.142, .97), ring(-.150, 1), ring(-.205, 1), ring(-.222, .92)], POL)
# the X: two plates and the core between them
plate(both([(.040, 1.348), (.103, 1.402), (.103, 1.440), (.080, 1.465)]), -.218, -.240, .007, MET)
plate(both([(.070, 1.132), (.098, 1.158), (.098, 1.205), (.040, 1.256)]), -.218, -.240, .007, MET)
plate([(.036 * math.cos(math.pi * (i + .5) / 4), 1.302 + .040 * math.sin(math.pi * (i + .5) / 4)) for i in range(8)], -.218, -.246, .006, MET, .84)
plate([(.020 * math.cos(math.pi * (i + .5) / 4), 1.302 + .023 * math.sin(math.pi * (i + .5) / 4)) for i in range(8)], -.244, -.249, .002, RUB)
p.box(-.045, .045, 1.415, 1.448, -.2445, -.236, RUB, .003)  # the lid's grip, the foot
p.box(-.050, .050, 1.150, 1.166, -.2445, -.236, RUB, .003)
for s in (-1, 1):
    for k in range(5):  # vents at the waist
        p.box(*sorted((s * .050, s * .084)), 1.276 + k * .0115, 1.282 + k * .0115, -.226, -.215, RUB)
    for y in (1.178, 1.43):  # bolts
        p.cyl((s * .086, y, -.236), (s * .086, y, -.2435), .006, RUB, 6)
    for y0, y1 in ((1.17, 1.235), (1.36, 1.43)):  # plates down the sides
        p.box(*sorted((s * .112, s * .1235)), y0, y1, -.196, -.156, MET, .005)
    # antennas, folded a little outward
    p.cyl((s * .092, 1.470, -.178), (s * .112, 1.470, -.178), .013, MET, 10)
    p.cyl((s * .106, 1.476, -.178), (s * .111, 1.505, -.183), .0085, RUB, 8, r1=.0075)
    p.cyl((s * .111, 1.505, -.183), (s * .127, 1.610, -.203), .0068, RUB, 8, r1=.0048)
# the handle
p.box(-.048, .048, 1.505, 1.517, -.183, -.165, RUB, .004)
for s in (-1, 1):
    p.box(*sorted((s * .036, s * .048)), 1.470, 1.508, -.181, -.167, MET, .002)
# the modules at the bottom corners, each held by a band: the camera's (left), a battery's (right)
for s in (-1, 1):
    x0, x1 = sorted((s * .112, s * .162))
    p.box(x0, x1, 1.118, 1.228, -.212, -.140, POL, .010)
    p.box(x0 - .002, x1 + .002, 1.165, 1.185, -.2145, -.1375, WEB, .006)
    p.box(x0 + .010, x1 - .010, 1.196, 1.219, -.2155, -.206, MET, .003)
    if s > 0:
        p.cyl((.137, 1.142, -.205), (.137, 1.142, -.222), .0155, MET, 14)
        p.cyl((.137, 1.142, -.220), (.137, 1.142, -.2235), .011, RUB, 12)
    else:
        p.cyl((-.137, 1.222, -.176), (-.137, 1.240, -.176), .011, MET, 10)
        p.box(-.149, -.125, 1.132, 1.154, -.2155, -.206, RUB, .003)

for s in (-1, 1):
    # over the shoulder, from the pack's top to under the chest; then round the ribs to the pack's bottom
    mid = lambda q: (q.x, 1.36, -.01)
    over = [Vector((s * .080, 1.452, -.146))]
    for k in range(17):
        t = math.radians(128 - k * 11.2)  # from behind, over the top, down the front
        x = s * (.088 + .024 * math.sin(math.pi * min(1, k / 10)))
        over.append(skin((x, 1.36, -.01), (0, math.sin(t), math.cos(t)), .235))
    over = lifted(evened(over), mid, .044)
    ribbon(over, mid, .044, .003, .013, WEB)
    ribbon(over[6:21], mid, .052, .001, .008, RUB)  # the pad under it
    ribbon(over[26:29], mid, .054, .006, .020, RUB)  # buckles
    ribbon(over[22:25], mid, .050, .006, .018, MET)
    end = over[-1]
    round_ = [end + Vector((0, .010, 0))]
    for k in range(1, 13):
        t = math.atan2(end.z, abs(end.x)) * (1 - k / 12) + math.radians(-52) * k / 12
        y = end.y + (1.150 - end.y) * k / 12
        round_.append(skin((0, y, 0), (s * math.cos(t), 0, math.sin(t)), .25))
    round_.append(Vector((s * .100, 1.150, -.150)))
    round_ = evened(round_)
    ribbon(round_, lambda q: (0, q.y, 0), .026, .003, .010, WEB)
    ribbon(round_[4:6], lambda q: (0, q.y, 0), .036, .005, .016, RUB)
# the chest strap and its clip
chest = evened([skin((x / 100, 1.335, 0), (0, 0, 1), .3) for x in range(-9, 10, 2)])
ribbon(chest, lambda q: (q.x, q.y, -1), .024, .005, .012, WEB)
c = skin((0, 1.335, 0), (0, 0, 1), .3)
p.box(-.024, .024, 1.319, 1.351, c.z + .004, c.z + .022, RUB, .005)

export(p, "SM_Gear_Backpack", OUT)
print("PECA SM_Gear_Backpack |", p.tris(), "triangulos |", [[round(v, 3) for v in b] for b in p.bounds()])
