"""The character's backpack and its waist belt, on the orthographic views of the reference sheet (tools/models/sheets/backpack.json).

    blender -b --factory-startup --python tools/models/gear_backpack.py -- <out folder with the T_Gear_ textures> <assets/player/ybot.fbx>

Points are (dx, py, sp): pixels of the sheet, from the middle of the back view (to the right there = the character's right), down the
picture, and across the side view (outward = small). The straps are laid on the body by rays, so they follow this body, not the sheet's
empty loops; another body only needs this run again. No lights (owner, 19/12/2026): the sheet's strips are dark slots.
"""
import math
import os
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gear_kit  # noqa: E402
from gear_mats import EDG, GRI, MET, PLT, POL, RUB, WEB  # noqa: E402
from prop_kit import Piece, export  # noqa: E402

OUT, BODY = sys.argv[sys.argv.index("--") + 1:][:2]
PX = .0022


def at(dx, py, sp):
    return Vector((-dx * PX, 1.505 - (py - 208) * PX, -.128 + (sp - 930) * PX))


IN = Vector((0, 0, 1))  # from outside toward the back


def plate(p, points, faces, mt=POL, deep=5.0, bevel=1.0, inward=None, mirror=True, edge=PLT):
    gear_kit.armour(p, at, points, faces, mt, deep, bevel, PX, inward or (lambda q: IN), edge, mirror, EDG if mt == PLT else None)


def shell(p):
    """The body: straight sides, then slanted in all round to the outer face."""
    half = [(21, 217), (30, 218.5), (43, 222), (49.5, 230), (51.5, 235), (51.5, 249), (49.2, 252), (49.2, 308), (54, 320.5), (54, 350), (51, 364.5), (39, 375)]
    outer = [(18, 222, 898), (24, 224, 899), (33, 229, 897.5), (37, 236, 894), (38, 242, 891), (38, 250, 889), (36.5, 254, 887), (36.5, 305, 887), (39, 318, 889.5), (40, 340, 891.5), (36, 354, 893), (28, 362, 895)]
    both = lambda pts: [at(*q) for q in pts] + [at(-q[0], *q[1:]) for q in reversed(pts)]
    p.loft([both([(x * .96, 296 + (y - 296) * .975, 927.5) for x, y in half]), both([(x, y, 925.5) for x, y in half]), both([(x, y, 902) for x, y in half]), both(outer)], POL)
    # a seam round the sides, and the padded back
    p.loft([both([(x * 1.006, 296 + (y - 296) * 1.004, sp) for x, y in half]) for sp in (916.4, 917.2)], RUB, caps=(False, False))
    for s in (1, -1):
        for pts in ([(5, 232), (22, 224), (34, 232), (36, 268), (24, 300), (6, 284)], [(7, 318), (18, 308), (36, 322), (34, 358), (8, 360)]):
            c = (sum(q[0] for q in pts) / len(pts), sum(q[1] for q in pts) / len(pts))
            p.loft([[at(s * (c[0] + (x - c[0]) * k), c[1] + (y - c[1]) * k, sp) for x, y in pts] for sp, k in ((926, 1), (930, 1), (932.5, .86))], RUB)


def outer_face(p):
    # the upper half of the X, over the shoulders
    plate(p, dict(a=(20.8, 217.5, 900.5), b=(29, 217.3, 901.5), c=(29.8, 224, 894.5), d=(42.5, 232, 896.5), e=(49.5, 230.5, 903), f=(52, 236, 904), g=(52, 249.8, 904), h=(40, 255.5, 893.5),
                  i=(18, 279, 881), j=(11.3, 272.2, 878.5), k=(0, 272.2, 878), l=(12.8, 248.2, 880.5), m=(0, 248.2, 880), n=(37.5, 238, 886.5), o=(36.5, 252, 886), x=(18.2, 226, 891)),
          ["mljk", "loij", "lno", "+abcx", "xcnl", "+cdn", "+def", "dfn", "nfgo", "ogh", "ohi"], PLT, deep=7, bevel=1.5)
    # its lid, sunk between the arms, with a grip
    plate(p, dict(a=(0, 217.5, 903), b=(20, 217.5, 903), c=(17.4, 226, 893.5), d=(12.4, 247.6, 883), e=(0, 247.6, 883), f=(0, 226, 893.5)), ["abcf", "fcde"], RUB, deep=4, bevel=.5)
    plate(p, dict(a=(0, 219.5, 899.3), b=(14.5, 219.5, 899.3), c=(13.2, 226, 892), d=(11, 230.5, 890), e=(0, 230.5, 890), f=(0, 226, 892)), ["abcf", "fcde"], deep=4)
    # the lower half of the X and the recess in it
    plate(p, dict(a=(0, 313.3, 878), b=(11.3, 313.3, 878.5), c=(16.5, 306.5, 880), d=(39, 330, 886.5), e=(41.5, 336, 888.5), f=(37, 349.5, 889.5), g=(20.8, 356.7, 887), h=(11.3, 330.5, 878.6), i=(0, 330.5, 878)),
          ["abhi", "+bch", "cdeh", "hefg"], PLT, deep=7, bevel=1.5)
    plate(p, dict(a=(0, 330.8, 879.6), b=(11, 330.8, 879.8), c=(15.2, 342, 881.5), d=(0, 342, 881.2)), ["abcd"], PLT, deep=4, bevel=.5)
    plate(p, dict(a=(0, 342, 883), b=(15.2, 342, 883), c=(20.3, 356.8, 888.2), d=(0, 356.8, 888.2)), ["abcd"], deep=5, bevel=.5)
    plate(p, dict(a=(0, 358.5, 888.8), b=(15.5, 358.5, 888.8), c=(13.5, 374, 898.6), d=(0, 374, 898.6)), ["abcd"], RUB, deep=3, bevel=.6)
    plate(p, dict(a=(37, 357.5, 891.5), b=(46, 352, 895), c=(50, 361.5, 899), d=(40.5, 371, 898.2)), ["abcd"], deep=4, bevel=1.4)
    # the core: dark frame, its plate, a light bar and a grille to each side
    plate(p, dict(a=(0, 271.5, 881.5), b=(10.8, 271.5, 881.5), c=(14.2, 278.5, 882), d=(14.2, 305, 882), e=(10.8, 313, 881.5), f=(0, 313, 881.5)), ["abcdef"], RUB, deep=5, bevel=1.4)
    plate(p, dict(a=(0, 278, 879.3), b=(8, 278, 879.3), c=(11.6, 282, 879.6), d=(11.6, 286, 879.6), e=(9.6, 288, 879.5), f=(9.6, 297, 879.5), g=(11.6, 299, 879.6), h=(11.6, 303, 879.6), i=(8, 306.6, 879.3), j=(0, 306.6, 879.3)),
          ["abcdefghij"], deep=3.5, bevel=.8)
    plate(p, dict(a=(15, 280.5, 881.5), b=(18.6, 281, 882), c=(18.6, 305, 882), d=(15, 305.5, 881.5)), ["abcd"], PLT, deep=5, bevel=1)
    for s in (1, -1):
        q = [at(s * x, y, z) for x, y, z in ((19, 279.5, 884.6), (23.8, 276, 885), (23.8, 311, 885), (19, 307, 884.6))]
        p.face(q, GRI, q[0] + IN * .02)
    plate(p, dict(a=(24.2, 276, 883.5), b=(35.2, 263.5, 885.2), c=(35.2, 323, 885.2), d=(24.2, 311.5, 883.5)), ["abcd"], deep=4, bevel=1)


def sides(p):
    for s in (1, -1):
        way = Vector((s * .62, 0, .78))  # the slanted panel goes in this way (x is turned: image right = -x)
        slant = lambda x, off=0.0: 887 + (x - 36.5) * 1.19 - off
        for y0, y1, cut in ((261, 293, 0), (297, 323, 3)):  # what were the light strips: frames with a dark slot
            plate(p, {k: (s * x, y, slant(x, 1.3 + (y > 300) * cut * 1.1)) for k, x, y in (("a", 38.2, y0), ("b", 46.6, y0 + 2), ("c", 46.6, y1 - cut), ("d", 38.2, y1))}, ["abcd"], deep=3, bevel=.9, inward=lambda q: way, mirror=False)
            plate(p, {k: (s * x, y, slant(x, 1.8 + (y > 303) * cut * 1.1)) for k, x, y in (("a", 40.8, y0 + 5), ("b", 44, y0 + 5), ("c", 44, y1 - 4 - cut), ("d", 40.8, y1 - 4 - cut))}, ["abcd"], RUB, deep=1.5, bevel=.3, inward=lambda q: way, mirror=False)
        flat = lambda q: Vector((s, 0, 0))
        plate(p, {k: (s * 52.4, y, z) for k, z, y in (("a", 902, 236), ("b", 916, 236), ("c", 916, 249.4), ("d", 902, 249.4))}, ["abcd"], deep=3, bevel=.6, inward=flat, mirror=False)
        plate(p, {k: (s * 51.2, y, z) for k, z, y in (("a", 907, 270), ("b", 912.5, 265), ("c", 923, 262.5), ("d", 923, 311), ("e", 907, 302))}, ["abcde"], deep=4, bevel=.9, inward=flat, mirror=False)
        plate(p, {k: (s * 51.6, y, z) for k, z, y in (("a", 910.5, 274), ("b", 914.5, 269.5), ("c", 922, 267.5), ("d", 922, 306), ("e", 910.5, 299.5))}, ["abcde"], RUB, deep=2, bevel=.4, inward=flat, mirror=False)


def ring(c, a, b, r, n=4):
    return [c + (a * math.cos(2 * math.pi * (i + .5) / n) + b * math.sin(2 * math.pi * (i + .5) / n)) * r for i in range(n)]


def antennas(p):
    for s in (1, -1):
        plate(p, dict(a=(s * 32.5, 222, 892.5), b=(s * 44, 221, 897), c=(s * 45.5, 229, 896.5), d=(s * 41, 234.5, 891), e=(s * 32.5, 229, 889)), ["abcde"], deep=7, bevel=1.4, mirror=False)
        p.box(*sorted((s * -37 * PX, s * -44 * PX)), at(0, 222, 0).y, at(0, 214, 0).y, at(0, 0, 902).z, at(0, 0, 909.5).z, POL, .002)
        for x0, x1, r in ((35.3, 38.4, 5.4), (39, 42, 5.4), (42.6, 45.7, 5.4), (34.9, 46.1, 3)):
            p.cyl(at(s * x0, 213, 905.7), at(s * x1, 213, 905.7), r * PX, RUB if r < 5 else PLT if x0 == 39 else POL, 14)
        path = [((40.5, 213, 905.7), 3.2, 2.4), ((42, 200, 916), 3.2, 2.3), ((41.5, 203, 913.8), 4.1, 2.8), ((42.6, 196, 919.3), 4.1, 2.6), ((49, 162, 943.5), 3.3, 1.7), ((49.4, 159.8, 945), 2.2, 1.1)]
        rows = []
        for (x, y, z), wide, thick in path:
            along = (at(s * 49.4, 159.8, 945) - at(s * 40.5, 213, 905.7)).normalized()
            flat = Vector((1, 0, 0)) - along * along.x
            deep = along.cross(flat).normalized()
            flat.normalize()
            c = at(s * x, y, z)
            rows.append([c + (deep * a * wide + flat * b * thick) * PX for a, b in ((-1, -.55), (-.7, -1), (.7, -1), (1, -.55), (1, .55), (.7, 1), (-.7, 1), (-1, .55))])
        p.loft(rows[:2], POL)
        p.loft(rows[2:], POL)
    # the handle
    way = [(17.6, 219.5), (13.2, 210), (-13.2, 210), (-17.6, 219.5)]
    rows = []
    for i, (x, y) in enumerate(way):
        out = Vector((.35 * (1 if x > 0 else -1), -1)) if 0 < i < 3 else Vector((.9 * (1 if x > 0 else -1), -.45))
        c = at(x, y, 921.7)
        o = Vector((-out.x, -out.y, 0)).normalized() * 2.1 * PX
        rows.append([c + o - IN * 3.2 * PX, c + o + IN * 3.2 * PX, c - o + IN * 3.2 * PX, c - o - IN * 3.2 * PX])
    p.loft(rows, POL)


def module(p):
    """The camera docked at the lower left corner."""
    box = lambda x0, x1, y0, y1, z0, z1, mt, b: p.box(*sorted((-x0 * PX, -x1 * PX)), at(0, y1, 0).y, at(0, y0, 0).y, at(0, 0, z0).z, at(0, 0, z1).z, mt, b * PX)
    box(-57, -51, 334, 364, 897, 914, PLT, 1)  # the rail
    box(-71.8, -55.5, 333.5, 367.3, 890, 912, POL, 2.6)
    box(-67.5, -59.5, 340, 356, 889.2, 892, PLT, .8)
    box(-65.5, -61.5, 342.5, 353.5, 888.6, 891, RUB, .6)
    box(-67, -60, 359.3, 361.3, 889.5, 891, RUB, .3)
    c = (-62.3, 326)
    for z0, z1, r, mt in ((887, 913, 8.8, POL), (884.5, 889, 9.6, PLT), (884, 886, 8, RUB), (897, 899, 9.1, RUB), (911, 914.5, 7.4, RUB)):
        p.cyl(at(*c, z0), at(*c, z1), r * PX, mt, 18)
    p.cyl(at(*c, 883.2), at(*c, 885), 3.5 * PX, POL, 14, r1=6.6 * PX)
    box(-58, -52, 322, 330, 896, 908, POL, 1)


def webbing(p, path, out, wide, mt=WEB, thick=1.1):
    """A flat band through points of the sheet; `out` = away from what it lies on, at each point."""
    rows = []
    for i, q in enumerate(path):
        along = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
        o = Vector(out[i])
        o = (o - along * o.dot(along)).normalized()
        side = along.cross(o) * wide * PX / 2
        o = o * thick * PX
        rows.append([q - side - o * .6, q - side * .96 + o, q + side * .96 + o, q + side - o * .6])
    p.loft(rows, mt)


def loop(p, c, along, out, wide, long, mt=PLT, bar=1.15):
    """A buckle's frame round a band: four bars."""
    along, out = Vector(along).normalized(), Vector(out).normalized()
    side = along.cross(out).normalized()
    c = c + out * 1.3 * PX
    a, b = along * long * PX / 2, side * wide * PX / 2
    for q0, q1 in ((-a - b, a - b), (a - b, a + b), (a + b, -a + b), (-a + b, -a - b)):
        d = (q1 - q0).normalized() * bar * PX
        p.bar(c + q0 - d, c + q1 + d, bar * 2 * PX, mt, caps="01")


def bands(p):
    for s in (1, -1):
        pts = [(33.5, 338, 885.2), (40, 339.5, 887.8), (47, 341, 895.5), (52.5, 342.5, 901), (55.2, 343.5, 906), (55.4, 345, 916), (55.4, 346, 926)]
        out = [(0, 0, -1), (-s * .3, 0, -1), (-s * .7, 0, -.8), (-s * .8, 0, -.6), (-s, 0, -.2), (-s, 0, 0), (-s, 0, 0)]
        q = [at(s * x, *r) for x, *r in pts]
        webbing(p, q, out, 12)
        loop(p, q[0], q[1] - q[0], out[0], 14.5, 4.5)
        loop(p, (q[2] + q[3]) / 2, q[3] - q[2], out[2], 14.5, 3.6)
        p.box(*sorted((-s * 55 * PX, -s * 57.4 * PX)), at(0, 352.5, 0).y, at(0, 337.5, 0).y, at(0, 0, 907.5).z, at(0, 0, 915).z, WEB, .001)
        pts = [(26, 354.5, 886.2), (27.8, 360, 889.5), (29.8, 368, 896.2), (31, 374.6, 901), (31.2, 375.9, 906), (31.2, 375.9, 922)]
        out = [(0, 0, -1), (0, -.4, -1), (0, -.7, -.8), (0, -.8, -.6), (0, -1, -.2), (0, -1, 0)]
        q = [at(s * x, *r) for x, *r in pts]
        webbing(p, q, out, 9.5)
        loop(p, (q[1] + q[2]) / 2, q[2] - q[1], out[2], 11.5, 3.6)


def marks(p):
    """The dark strips where the sheet has lights, and the small notches of the plates."""
    tree = gear_kit.tree_of(p)
    for s in (1, -1):
        for x0, y0, x1, y1, r in ((31, 256.5, 21.6, 268, 1.1), (30.2, 238.8, 32.4, 241.6, .7), (21, 315.5, 17.4, 319.8, .8), (22.6, 341, 24.6, 344.6, .5), (9.4, 250, 10.6, 251.6, .6)):
            gear_kit.slot(p, tree, at(s * x0, y0, 880), at(s * x1, y1, 880), r * PX, IN, high=.0012, parts=6)
    gear_kit.slot(p, tree, at(-9.3, 353, 880), at(9.3, 353, 880), 1.1 * PX, IN, PLT, .0012)


# ---- the harness, on the body
def load_body():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=BODY)
    vs, fs = [], []
    for o in bpy.data.objects:
        if o.type == "MESH":
            n = len(vs)
            vs += [Vector((q.x, q.z, -q.y)) for q in (o.matrix_world @ v.co for v in o.data.vertices)]
            fs += [[n + i for i in f.vertices] for f in o.data.polygons]
    return BVHTree.FromPolygons(vs, fs)


body = load_body()


def skin(middle, way, far):
    """The body's outside, seen from `far` metres out along `way`."""
    way = Vector(way).normalized()
    hit = body.ray_cast(Vector(middle) + way * far, -way, far)
    return hit[0] if hit[0] else Vector(middle) + way * .05


def evened(path, times=3):
    for _ in range(times):
        path = [path[0]] + [(a + b * 2 + c) / 4 for a, b, c in zip(path, path[1:], path[2:])] + [path[-1]]
    return path


def frame(path, i, middle):
    along = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
    out = path[i] - Vector(middle(path[i]))
    out = (out - along * out.dot(along)).normalized()
    return along, out, along.cross(out)


def lifted(path, middle, wide, twice=True):
    """The path with more points, each one out of the body over the strap's whole width."""
    if twice:
        path = [q for a, b in zip(path, path[1:]) for q in (a, (a + b) / 2)] + [path[-1]]
    done = []
    for i, q in enumerate(path):
        _, out, side = frame(path, i, middle)
        more = 0
        for s in (-.5, 0, .5):
            hit = body.ray_cast(q + side * wide * s + out * .04, -out, .04)
            if hit[0]:
                more = max(more, .04 - hit[3])
        done.append(q + out * more)
    return done


def ribbon(p, path, middle, wide, low, high, mt, round_=0.0):
    rings = []
    for i, q in enumerate(path):
        _, out, side = frame(path, i, middle)
        rings.append([q + side * wide / 2 * a + out * h for a, h in ((-1, low), (-1, high - round_), (-.86, high), (.86, high), (1, high - round_), (1, low))])
    p.loft(rings, mt)


def buckle(p, path, i, middle, wide, long, off, mt=PLT):
    along, out, _ = frame(path, i, middle)
    loop(p, path[i] + out * off, along, out, wide / PX, long / PX, mt)


def clip(p, c, wide, tall, deep):
    """A side-release clip: two halves with the gap between them."""
    for s in (-1, 1):
        p.box(*sorted((c.x + s * wide * .12, c.x + s * wide / 2)), c.y - tall / 2, c.y + tall / 2, c.z, c.z + deep, MET, .0025)
    p.box(c.x - wide * .3, c.x + wide * .3, c.y - tall * .28, c.y + tall * .28, c.z + .001, c.z + deep * .8, MET, .002)


def harness(p):
    for s in (-1, 1):
        mid = lambda q: (q.x, 1.36, -.01)
        over = [Vector((s * .078, 1.477, -.140))]
        for k in range(17):
            t = math.radians(128 - k * 11.2)  # from behind, over the top, down the front
            x = s * (.088 + .024 * math.sin(math.pi * min(1, k / 10)))
            over.append(skin((x, 1.36, -.01), (0, math.sin(t), math.cos(t)), .235))
        over = lifted(evened(over), mid, .048)
        n = len(over)
        ribbon(p, over[:n - 5], mid, .050, .002, .0095, WEB, .003)  # the padded strap, edged
        ribbon(p, over[2:n - 5], mid, .036, .006, .0108, RUB)
        ribbon(p, over[:], mid, .025, .008, .0135, WEB)  # the webbing along it
        ribbon(p, over[17:19], mid, .042, .009, .0155, WEB)
        buckle(p, over, 20, mid, .022, .020, .013)  # the ring
        buckle(p, over, n - 4, mid, .034, .024, .011)
        tail = over[n - 3]
        _, out, _ = frame(over, n - 3, mid)
        end = [tail + out * .014, tail + out * .019 + Vector((0, -.030, 0)), tail + out * .019 + Vector((0, -.058, 0))]
        ribbon(p, end, lambda q: q - out, .022, 0, .0025, WEB)
        # round the ribs to the pack's lower corner
        end = over[-1]
        low = at(-s * 55, 346, 926)
        round_ = [end + Vector((0, .010, 0))]
        for k in range(1, 12):
            t = math.atan2(end.z, abs(end.x)) * (1 - k / 12) + math.radians(-48) * k / 12
            y = end.y + (low.y - end.y) * k / 12
            round_.append(skin((0, y, 0), (s * math.cos(t), 0, math.sin(t)), .25))
        round_ = lifted(evened(round_), lambda q: (0, q.y, 0), .026, False) + [low]
        ribbon(p, round_, lambda q: (0, q.y, min(0, q.z + .06)), .026, .002, .0055, WEB)
    chest = evened([skin((x / 100, 1.340, 0), (0, 0, 1), .3) for x in range(-9, 10, 2)])
    ahead = lambda q: (q.x, q.y, -1)
    ribbon(p, chest, ahead, .024, .004, .009, WEB)
    for i in (1, len(chest) - 2):
        buckle(p, chest, i, ahead, .032, .022, .010)
    clip(p, skin((0, 1.340, 0), (0, 0, 1), .3) + Vector((0, 0, .006)), .056, .032, .012)


def belt():
    """The waist belt: padded wings from the pack, webbing and a clip in front. Apart, for the lower back's bone."""
    p = Piece()
    y, mid = at(0, 368, 0).y, lambda q: (0, q.y, 0)
    path = []
    for k in range(33):
        t = math.radians(-90 + 360 * k / 32)  # all round, from behind
        path.append(skin((0, y, 0), (math.cos(t), 0, math.sin(t)), .3))
    path = lifted(evened(path, 2), mid, .030, False)
    ribbon(p, path[2:13], mid, .062, .002, .0105, WEB, .003)
    ribbon(p, path[20:31], mid, .062, .002, .0105, WEB, .003)
    for a, b in ((3, 12), (21, 30)):
        ribbon(p, path[a:b], mid, .046, .008, .0118, RUB)
    ribbon(p, path[2:31], mid, .027, .0085, .0145, WEB)
    for i in (11, 21):
        buckle(p, path, i, mid, .034, .010, .012, WEB)
    c = path[16]
    clip(p, Vector((0, c.y, c.z + .009)), .064, .036, .014)
    return p


def pack():
    p = Piece()
    shell(p), outer_face(p), sides(p), marks(p), antennas(p), module(p), bands(p), harness(p)
    return p


made = [("SM_Gear_Backpack", pack()), ("SM_Gear_Waistbelt", belt())]
for name, q in made:
    export(q, name, OUT)
    print("PECA", name, "|", q.tris(), "triangulos |", [[round(v, 3) for v in b] for b in q.bounds()])
