"""The character's balaclava: cloth cowl with half mask and ear cups (on the Head bone), and its collar (on the Neck bone).

    blender -b --factory-startup --python tools/models/gear_head.py -- <assets/gear>

Made on the orthographic views of the reference: every number here is a pixel of that picture (head_shape.py), points are (dx, py, sp).
No lights (owner, 19/12/2026). The body's own head is hidden under it (wear: hides): the strip of face is part of this piece.
"""
import math
import os
import sys

import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import head_shape as H  # noqa: E402
from gear_mats import COW, FAC, PLT, POL, RUB  # noqa: E402
from prop_kit import Piece, export  # noqa: E402

OUT = sys.argv[sys.argv.index("--") + 1]
CENTRE = Vector((0, 1.655, .005))


def at(dx, py, sp):
    return Vector([float(c) for c in H.metres(dx, py, sp)])


def pictured(p, pts, uvs, mt, inside, smooth=True):
    """A face with its own places in the texture."""
    known = {tuple(round(c, 6) for c in q): w for q, w in zip(pts, uvs)}
    p.face(pts, mt, inside, smooth, uv=lambda q, n: known[tuple(round(c, 6) for c in q)])


def front(dx, py, off=0.0):
    """The cowl's point seen at (dx, py) in the front view, `off` pixels out."""
    w, f = np.interp(py, H.COWL[:, 0], H.COWL[:, 1]), np.interp(py, H.COWL[:, 0], H.COWL[:, 2])
    z = max(0, 1 - min(1, abs(dx) / w) ** 1.85) ** (1 / 1.85)
    q = at(dx, py, 932 - z * (932 - f))
    out = q - CENTRE
    out.y *= .25
    return q + out.normalized() * off * H.PX


def cowl(p):
    n = 56
    turn = [k * 360 / n - 180 for k in range(n + 1)]
    rows = [170.5, 172.5, 176, 181, 187, 194, 201, 208, 215, 221, 226, 231, 236, 241, 246, 251, 256, 261, 267, 274, 282, 290, 298, 306, 313]
    edge = H.eyes()
    hole = lambda x, y: sum((b[1] > y) != (c[1] > y) and x < (c[0] - b[0]) * (y - b[1]) / (c[1] - b[1]) + b[0] for b, c in zip(edge, edge[1:] + edge[:1])) % 2

    def spot(a, py):
        dx, sp = H.ring(H.COWL, a, py)
        return [float(dx), float(py), float(sp), (a + 180) / 360, float(H.cowl_v(py))]
    grid = [[spot(a, min(y, float(H.cowl_edge(a)))) for a in turn] for y in rows]
    gone = set()
    for r in range(len(rows) - 1):
        for i in range(n):
            c = [sum(g[k] for g in (grid[r][i], grid[r][i + 1], grid[r + 1][i + 1], grid[r + 1][i])) / 4 for k in range(3)]
            if c[2] < 932 and hole(c[0], c[1]):
                gone.add((r, i))
    for r in range(len(rows)):  # what borders the opening goes exactly onto its edge (in the front view)
        for i in range(n + 1):
            near = [(r + a, i + b) in gone for a in (-1, 0) for b in (-1, 0)]
            if any(near) and not all(near):
                g, best = grid[r][i], None
                for b, c in zip(edge, edge[1:] + edge[:1]):
                    d = (c[0] - b[0], c[1] - b[1])
                    t = min(1, max(0, ((g[0] - b[0]) * d[0] + (g[1] - b[1]) * d[1]) / (d[0] ** 2 + d[1] ** 2)))
                    q = (b[0] + d[0] * t, b[1] + d[1] * t)
                    m = math.hypot(g[0] - q[0], g[1] - q[1])
                    best = min(best or (9e9,), (m, q))
                x, y = best[1]
                w, f = np.interp(y, H.COWL[:, 0], H.COWL[:, 1]), np.interp(y, H.COWL[:, 0], H.COWL[:, 2])
                z = max(0, 1 - min(1, abs(x) / w) ** 1.85) ** (1 / 1.85)
                a = math.degrees(math.atan2(x / w, z))
                grid[r][i] = [x, y, 932 - z * (932 - f), (a + 180) / 360, float(H.cowl_v(y))]
    for r in range(len(rows) - 1):
        for i in range(n):
            if (r, i) not in gone:
                four = [grid[r][i], grid[r][i + 1], grid[r + 1][i + 1], grid[r + 1][i]]
                pictured(p, [at(*g[:3]) for g in four], [g[3:] for g in four], COW, CENTRE)
    for i in range(n):  # the crown's middle, and the lower edge turned in
        a, b = grid[0][i], grid[0][i + 1]
        pictured(p, [at(0, 170, 933), at(*a[:3]), at(*b[:3])], [(a[3], 1), a[3:], b[3:]], COW, CENTRE)
        a, b = (at(*grid[-1][k][:3]) for k in (i, i + 1))
        tuck = lambda q: q + (CENTRE - q).normalized() * .010 + Vector((0, .004, 0))
        p.face([a, b, tuck(b), tuck(a)], RUB, None, True)


def rim(p):
    """The bound edge of the eyes' opening: a dark roll all round."""
    path = H.eyes()
    n = len(path)
    rings = []

    def lie(x, y, off, sp, out):
        """On the cloth, or where the mask's edge needs it."""
        if sp is None:
            return front(x, y, off)
        return at(x, y, sp - off)
    for i, ((x, y), sp) in enumerate(zip(path, H.eyes_sp())):
        (x0, y0), (x1, y1) = path[i - 1], path[(i + 1) % n]
        d = Vector((x1 - x0, y1 - y0)).normalized()
        out = Vector((d.y, -d.x))
        if out.dot(Vector((x, y - 240))) < 0:
            out = -out
        rings.append([lie(x + out.x * k, y + out.y * k, o, sp, out) for k, o in ((-1.9, -6), (-1.6, .2), (-.3, 1.4), (1.2, 1.1), (2.3, -1.2), (4.2, -4))])
    for a, b in zip(rings, rings[1:] + rings[:1]):
        mid = (a[0] + a[4] + b[0] + b[4]) / 4 + (CENTRE - a[2]).normalized() * .006
        for k in range(5):
            p.face([a[k], a[k + 1], b[k + 1], b[k]], RUB, mid, True)


def face_strip(p):
    """Brow, sockets, nose and cheeks under the opening; the drawing does the rest."""
    def deep(x, y):
        x = abs(x)
        z = (1 - min(1, x / 47) ** 2) ** .5
        bump = lambda cx, cy, rx, ry: math.exp(-((x - cx) / rx) ** 2 - ((y - cy) / ry) ** 2)
        return 932 - 54 * z - 1.5 * bump(14, 232, 14, 4) + 3.2 * bump(17, 240, 8, 4) - 1.6 * bump(19, 241, 5, 3) - (2 + max(0, y - 236) * .42) * bump(0, y, 5.5, 1) - 1.2 * bump(24, 253, 10, 5)
    xs = [-38, -33, -28, -24, -20, -16, -12, -8, -4, 0, 4, 8, 12, 16, 20, 24, 28, 33, 38]
    ys = [223, 227, 230, 233, 236.5, 240, 243.5, 247, 251, 254.5, 257.5]
    edge = H.EYES

    def spot(x, y):  # not past the bound edge, or the skin shows under it
        low = float(np.interp(abs(x), [e[0] for e in edge[:9]], [e[1] for e in edge[:9]])) + 1
        y = min(y, low)
        return place(x, y)
    place = lambda x, y: (at(x, y, deep(x, y)), ((x + 44) / 88, 1 - (y - 218) / 46))
    for y0, y1 in zip(ys, ys[1:]):
        for x0, x1 in zip(xs, xs[1:]):
            four = [spot(*q) for q in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))]
            pictured(p, [f[0] for f in four], [f[1] for f in four], FAC, CENTRE)


def armour(p, points, faces, mt=POL, deep=5.0, bevel=1.1, mirror=True):
    """A hard plate of several facets: `points` name -> (dx, py, sp), `faces` strings of names. Its border is bevelled and goes in
    `deep` pixels toward the head. A face written "+abc" is of the lighter plate, like every bevel."""
    light = {f[1:] for f in faces if f[0] == "+"}
    faces = [f.lstrip("+") for f in faces]
    for s in (1, -1) if mirror else (1,):
        q = {k: at(s * v[0], *v[1:]) for k, v in points.items()}
        edges = [(f[i], f[(i + 1) % len(f)]) for f in faces for i in range(len(f))]
        border = [e for e in edges if (e[1], e[0]) not in edges and edges.count(e) == 1 and points[e[0]][0] + points[e[1]][0] > 0]
        middle = sum(q.values(), Vector()) / len(q)
        inner, low, root = {}, {}, {}
        for k in {k for e in border for k in e}:
            to_head = Vector((0, q[k].y, -.01)) - q[k]
            to_head.normalize()
            sides = [(q[a if b == k else b] - q[k]).normalized() for a, b in border if k in (a, b)]
            into = sum(sides, Vector())
            if into.length < .25 or into.dot(middle - q[k]) < 0:
                into = middle - q[k]
            into = into - to_head * into.dot(to_head)
            if points[k][0] == 0:
                into.x = 0  # the two halves stay joined
            inner[k] = q[k] + into.normalized() * bevel * 1.3 * H.PX
            low[k] = q[k] + to_head * bevel * H.PX
            root[k] = q[k] + to_head * deep * H.PX
        top = {**q, **inner}
        behind = lambda pts: sum(pts, Vector()) / len(pts) + (Vector((0, 1.655, -.01)) - middle).normalized() * .02
        for f in faces:
            pts = [top[k] for k in f]
            p.face(pts, PLT if f in light else mt, behind(pts))
        for a, b in border:
            c = (q[a] + q[b]) / 2
            back = c + (middle - c) * .25 + (Vector((0, c.y, -.01)) - c).normalized() * .012
            p.face([top[a], top[b], low[b], low[a]], PLT if mt == POL else mt, back)
            p.face([low[a], low[b], root[b], root[a]], mt, back)


def mask(p):
    start = len(p.faces)
    # the snout: bridge (a, b, n, m), cheek facets under the eyes, the long front plate
    armour(p, dict(a=(0, 250.5, 867.5), b=(5.5, 251.5, 869), c=(12, 256, 873), d=(19, 259.5, 878.5), e=(26, 261, 884.5), f=(30.5, 268.5, 887.5), n=(0, 262, 862.3), m=(5.5, 262.5, 863.5),
                   N=(0, 265, 865.6), M=(7.5, 266, 866.6), g=(14, 267, 870.5), h=(22.5, 277, 881.5), i=(15, 299.5, 877), j=(8.5, 300.5, 872.8), J=(0, 300.5, 872.2)),
           ["+abmn", "bcgm", "cdg", "defg", "nmMN", "mgM", "NMjJ", "Mgij", "gfh", "ghi"], deep=8)
    # cheek frame: from beside the nose, under the eye, back to the ear cup
    armour(p, dict(a=(27.2, 260.5, 884), b=(34, 254.5, 891.5), c=(39.5, 247, 901.5), d=(46.5, 243, 918), e=(50, 248.5, 921), f=(49, 257.5, 921), g=(45, 261, 908), h=(33, 269.5, 888.5), r=(30.5, 264, 884.5), s=(39, 256, 896.5)),
           ["+absr", "+bcs", "+cdes", "rsgh", "sefg"], deep=7)
    # what is behind the openings beside the snout
    armour(p, dict(a=(27, 266, 890), b=(40, 266, 905), c=(38, 282, 907), d=(25, 301, 896), e=(14, 300, 882), f=(21, 277, 887)), ["abcf", "cdef"], RUB, deep=4, bevel=.3)
    # jaw: the big plate by the ear, its bevelled bar, down to the chin
    armour(p, dict(a=(43, 265, 905.5), b=(48, 260.5, 921.5), c=(46.5, 275, 930), d=(41, 291.5, 924), e=(30.5, 303.5, 903), f=(21, 298.5, 886.5), g=(33.5, 280, 898.5), h=(37.5, 283, 905), i=(25, 302, 893)),
           ["abch", "ahg", "hcd", "+ghif", "hdei"], deep=8)
    armour(p, dict(a=(0, 299, 874.5), b=(11, 299.5, 876.5), c=(23.5, 301, 889.5), d=(29.5, 305, 900), e=(21.5, 311, 888.5), f=(11.5, 314.5, 879), g=(0, 315, 877.5)), ["abfg", "bcef", "cde"], deep=14)
    armour(p, dict(a=(0, 300, 870.5), b=(8.8, 300, 871.5), c=(11, 303, 873), d=(11.3, 309.8, 875), e=(8.5, 312.8, 875), f=(0, 312.8, 874)), ["+abef", "+bcde"], deep=7, bevel=2)
    # two slots a side, cut from what is in front of them
    tree = BVHTree.FromPolygons(*flat([f[0] for f in p.faces[start:]]))
    for s in (1, -1):
        for x0, y0, x1, y1 in ((9.2, 282.8, 15.2, 288.2), (9.8, 290, 14.8, 294.8)):
            d = Vector((x1 - x0, y1 - y0)).normalized() * 1.0
            cut = []
            for k in range(7):  # laid on the facets under it, piece by piece
                x, y = x0 + (x1 - x0) * k / 6, y0 + (y1 - y0) * k / 6
                hits = [tree.ray_cast(at(s * (x + d.y * e), y - d.x * e, 800), Vector((0, 0, -1)))[0] for e in (1, -1)]
                cut.append([hits[0] - Vector((0, 0, .002)), hits[0] + Vector((0, 0, .0007)), hits[1] + Vector((0, 0, .0007)), hits[1] - Vector((0, 0, .002))])
            p.loft(cut, RUB)
        for y, z in ((269.5, 913), (284, 922)):  # screws of the jaw plate
            hit = tree.ray_cast(at(s * 100, y, z), Vector((-s, 0, 0)))[0]
            if hit:
                p.cyl(hit - Vector((s * .002, 0, 0)), hit + Vector((s * .0005, 0, 0)), .0019, RUB, 8)


def flat(polys):
    vs, fs = [], []
    for f in polys:
        fs.append(range(len(vs), len(vs) + len(f)))
        vs += f
    return vs, fs


def ear(p, s):
    """Ear cup, tall and thin: rubber pad, bevelled cup, a plate with its slot."""
    def ring(x, y0, y1, z0, z1, cut):
        c = [(z0, y0 + cut), (z0 + cut, y0), (z1 - cut, y0), (z1, y0 + cut), (z1, y1 - cut), (z1 - cut * .8, y1), (z0 + cut, y1), (z0, y1 - cut)]
        return [at(s * (x + (941 - z) * -.02), y, z) for z, y in c]
    p.loft([ring(42, 222.5, 275, 922, 959.5, 10), ring(49.5, 222.5, 275, 922, 959.5, 10), ring(50.5, 223.3, 274.2, 922.8, 958.7, 10)], RUB)
    p.loft([ring(50, 225, 272.5, 924.5, 957.5, 9.5), ring(51.5, 225, 272.5, 924.5, 957.5, 9.5), ring(54.6, 230, 268.5, 928.3, 955.2, 8)], PLT)
    p.loft([ring(54, 231.2, 267.3, 929.2, 954.4, 7.6), ring(54.75, 231.2, 267.3, 929.2, 954.4, 7.6)], RUB)
    p.loft([ring(54.5, 232.2, 266.3, 930.1, 953.6, 7.2), ring(55.6, 232.8, 265.7, 930.7, 953, 7)], POL)
    d = Vector((7, -6)).normalized()
    pts = [(935.5 - d.y, 247 + d.x), (945.5 - d.y, 238.5 + d.x), (945.5 + d.y, 238.5 - d.x), (935.5 + d.y, 247 - d.x)]
    p.loft([[at(s * x, y, z) for z, y in pts] for x in (55, 56)], RUB)
    for y0, y1 in ((238, 252), (256, 264)):  # grilles on its front side
        p.loft([[at(s * x, y, z) for x, y, z in ((50.6 + o, y0, 923.6 - o), (53.2 + o, y0 + 1, 926.6 - o), (53.2 + o, y1 - 1, 926.6 - o), (50.6 + o, y1, 923.6 - o))] for o in (-.6, .35)], RUB)


def head():
    p = Piece()
    cowl(p), rim(p), face_strip(p), mask(p)
    for s in (1, -1):
        ear(p, s)
    return p


def collar():
    """The same cloth round the neck, down to the hem on the shoulders, in soft rolls."""
    p = Piece()
    n, rows = 36, [0, .12, .24, .34, .44, .54, .63, .72, .80, .88, .95, 1]
    grid = []
    for k, t in enumerate(rows):
        row = []
        for i in range(n + 1):
            a = i * 360 / n - 180
            py = float(H.collar_py(a, t))
            dx, sp = (float(c) for c in H.ring(H.COLLAR, a, py))
            q = at(dx, py, sp)
            roll = .0016 * math.sin(k * 2.2 + 1.3 * math.sin(math.radians(3 * a))) * (0 < k < 10) + .0012 * (k >= 10)
            row.append((q + Vector((q.x, 0, q.z + .02)).normalized() * roll, ((a + 180) / 360, float(H.collar_v(t)))))
        grid.append(row)
    for r0, r1 in zip(grid, grid[1:]):
        c = sum((q[0] for q in r0 + r1), Vector()) / (2 * n + 2)
        for i in range(n):
            four = [r0[i], r0[i + 1], r1[i + 1], r1[i]]
            pictured(p, [f[0] for f in four], [f[1] for f in four], COW, c)
    tuck = lambda q: q + Vector((-q.x, 0, -q.z - .02)).normalized() * .005 + Vector((0, .002, 0))
    for i in range(n):
        a, b = grid[-1][i][0], grid[-1][i + 1][0]
        p.face([a, b, tuck(b), tuck(a)], RUB, None, True)
    return p


for name, make in (("SM_Gear_Helmet", head), ("SM_Gear_Collar", collar)):
    q = make()
    export(q, name, OUT)
    print("PECA", name, "|", q.tris(), "triangulos |", [[round(v, 3) for v in b] for b in q.bounds()])
