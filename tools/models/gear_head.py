"""The character's head gear: helmet with half mask and ear cups (on the Head bone), and the collar under it (on the Neck bone).

    blender -b --factory-startup --python tools/models/gear_head.py -- <assets/gear>

Reference: inbox/proposta-de-personagem (balaclava, Personagem-referencia), without its lights. Made round the Y Bot's head, standing
as in its file (metres, feet at 0, front +z). Only the eyes are open: what shows there is the body's own face.
"""
import math
import os
import sys

from mathutils import Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gear_mats import CLO, MET, POL, RUB, SKU  # noqa: E402
from prop_kit import Piece, export  # noqa: E402

OUT = sys.argv[sys.argv.index("--") + 1]
TOP, DOME = 1.70, .126
# height: half width, front, back. Above TOP: a dome.
HEAD = [(1.53, .080, .106, .090), (1.56, .087, .119, .094), (1.59, .093, .127, .099), (1.62, .098, .134, .113), (1.66, .100, .138, .127), (TOP, .100, .136, .128)]


def blend(table, y):
    for a, b in zip(table, table[1:]):
        if y <= b[0]:
            t = max(0, (y - a[0]) / (b[0] - a[0]))
            return [u + (v - u) * t for u, v in zip(a[1:], b[1:])]
    return table[-1][1:]


def ring(w, f, b, y, a, off, sharp=2.25):
    """Point of an egg-shaped ring; a: degrees from the front (+z) toward +x."""
    s, c = math.sin(math.radians(a)), math.cos(math.radians(a))
    k = (abs(s) ** sharp + abs(c) ** sharp) ** (-1 / sharp)
    return Vector((s * k * (w + off), y, c * k * ((f if c > 0 else b) + off)))


def at(a, y, off=0.0):
    """A point of the helmet, `off` metres out of it."""
    if y <= TOP:
        return ring(*blend(HEAD, y), y, a, off)
    s = math.sqrt(max(0, 1 - ((y - TOP) / DOME) ** 2))
    q = ring(*(v * s for v in HEAD[-1][1:]), y, a, off * s)
    return q + Vector((0, off * (y - TOP) / DOME, 0))


def soft(x, a, b):
    t = min(1, max(0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


# the eyes' opening: lower and upper edge by the angle
WIDE = 43
low = lambda a: 1.650 + .014 * (1 - soft(abs(a), 0, 14)) + .018 * soft(abs(a), 28, WIDE)
high = lambda a: 1.704 - .016 * soft(abs(a), 26, WIDE)


def strip(p, path, wide, height, mt):
    """A band along `path` [(angle, y)] on the helmet, its border sunk into it (seams, rims)."""
    rows = []
    for i, (a, y) in enumerate(path):
        (a0, y0), (a1, y1) = path[max(i - 1, 0)], path[min(i + 1, len(path) - 1)]
        along = (at(a1, y1) - at(a0, y0)).normalized()
        q, out = at(a, y), (at(a, y, .01) - at(a, y)).normalized()
        side = along.cross(out).normalized()
        rows.append([q - side * wide / 2 - out * .002, q - side * wide * .3 + out * height, q + side * wide * .3 + out * height, q + side * wide / 2 - out * .002])
    for r0, r1 in zip(rows, rows[1:]):
        for k in range(3):
            p.face([r0[k], r0[k + 1], r1[k + 1], r1[k]], mt, sum(r0, Vector()) / 4 - (r0[1] - r0[0]) - (r0[2] - r0[3]), True)


def helmet():
    p = Piece()
    inside = Vector((0, 1.66, 0))
    turn = [k * 360 / 60 for k in range(60)]
    bottom = lambda a: 1.532 + .040 * soft(abs((a + 180) % 360 - 180), 60, 130)
    rows = [[at(a, bottom(a) + (TOP - bottom(a)) * k / 14) for a in turn] for k in range(15)]
    rows += [[at(a, TOP + DOME * math.sin(math.radians(f))) for a in turn] for f in (13, 26, 39, 52, 65, 78)]
    for r0, r1 in zip(rows, rows[1:]):
        for i in range(60):
            quad = [r0[i], r0[(i + 1) % 60], r1[(i + 1) % 60], r1[i]]
            c = sum(quad, Vector()) / 4
            a = math.degrees(math.atan2(c.x, c.z * .73))
            if c.z > 0 and abs(a) < WIDE and low(a) < c.y < high(a):
                continue
            p.face(quad, CLO, inside, True)
    for i in range(60):
        p.face([rows[-1][i], rows[-1][(i + 1) % 60], at(0, TOP + DOME)], CLO, inside, True)
    # rim of the eyes' opening (upper half; the mask makes the lower one)
    strip(p, [(a, high(a)) for a in range(-WIDE, WIDE + 1, 6)], .016, .0035, RUB)
    for s in (-1, 1):
        strip(p, [(s * WIDE, 1.700), (s * (WIDE + 1), 1.680), (s * WIDE, 1.655)], .016, .0035, RUB)
        # seams: round the ear and over the skull, the brow's panel
        strip(p, [(s * (102 + 50 * math.cos(t)), 1.665 + .095 * math.sin(t)) for t in [math.pi * k / 14 for k in range(15)]], .005, .0016, RUB)
        strip(p, [(s * 11, 1.714), (s * 13, 1.728), (s * 22, 1.736), (s * 26, 1.756), (s * 32, 1.780), (s * 60, 1.806)], .005, .0016, RUB)
    strip(p, [(a, 1.714) for a in range(-11, 12, 11)], .005, .0016, RUB)
    skull(p)
    mask(p)
    for s in (-1, 1):
        ear(p, s)
    return p


def skull(p):
    """Painted on the back: a patch over the cloth, its ground the same cloth."""
    place = lambda q, n: ((.045 - q.x) / .09, (q.y - 1.640) / .10)
    n = 10
    grid = []
    for k in range(n + 1):
        y, row = 1.640 + .10 * k / n, []
        for i in range(n + 1):
            x, lo, hi = -.045 + .09 * i / n, 90, 270
            for _ in range(24):  # the angle where the helmet is at that x
                mid = (lo + hi) / 2
                lo, hi = (mid, hi) if at(mid, y).x > x else (lo, mid)
            row.append(at(lo, y, .0012))
        grid.append(row)
    for r0, r1 in zip(grid, grid[1:]):
        for i in range(n):
            p.face([r0[i], r0[i + 1], r1[i + 1], r1[i]], SKU, (0, 1.66, 0), True, uv=place)


def mask(p):
    """Half mask: flat facets between these points (angle, height, out of the helmet), one side; the other is its mirror."""
    top = [(0, 1.671, .013), (9, 1.664, .009), (20, 1.648, .008), (33, 1.654, .008), (48, 1.672, .008), (66, 1.668, .009)]
    mid = [(0, 1.632, .027), (9, 1.630, .021), (20, 1.624, .013), (33, 1.622, .012), (48, 1.630, .012), (66, 1.636, .010)]
    low_ = [(0, 1.585, .024), (9, 1.583, .021), (20, 1.580, .012), (33, 1.584, .011), (48, 1.594, .011), (66, 1.606, .010)]
    chin = [(0, 1.548, .017), (9, 1.546, .016), (20, 1.546, .012), (33, 1.552, .010), (48, 1.565, .009), (66, 1.585, .008)]
    under = [(a, y - .010, -.004) for a, y, _ in chin]
    edge = [(a, y + .001, -.003) for a, y, _ in top]
    rows = [edge, top, mid, low_, chin, under]
    for s in (-1, 1):
        pt = lambda q: at(s * q[0], q[1], q[2])
        for k, (r0, r1) in enumerate(zip(rows, rows[1:])):
            for i in range(5):
                p.face([pt(r0[i]), pt(r0[i + 1]), pt(r1[i + 1]), pt(r1[i])], RUB if k in (2, 3) and i == 1 else POL, (0, 1.61, 0))
        for r0, r1 in zip(rows, rows[1:]):
            p.face([pt(r0[-1]), pt(r1[-1]), at(s * 69, r1[-1][1], -.003), at(s * 69, r0[-1][1], -.003)], POL, (0, 1.61, 0))
        # vents: three slanted slots on the cheek
        for k in range(3):
            a, y = 23 + k * 3.4, 1.608 - k * .009
            slab(p, [pt((a, y, 0)), pt((a + 8, y + .007, 0)), pt((a + 8, y + .0115, 0)), pt((a, y + .0045, 0))], .009, .0145, RUB)
        # cheek guard: from under the eye back to the ear cup
        band(p, s, [(24, 1.646), (34, 1.656), (44, 1.664), (56, 1.664), (68, 1.663), (80, 1.662)], [(29, 1.634), (37, 1.641), (46, 1.648), (57, 1.648), (68, 1.647), (80, 1.646)])
        # jaw bar, down to the chin
        band(p, s, [(27, 1.566), (37, 1.581), (48, 1.596), (59, 1.610), (70, 1.623), (80, 1.634)], [(31, 1.557), (40, 1.570), (50, 1.583), (60, 1.596), (70, 1.609), (80, 1.620)])
    # chin plate and the nose's ridge
    guard(p, [at(a, y) for a, y in ((-13, 1.573), (13, 1.573), (17, 1.560), (12, 1.546), (-12, 1.546), (-17, 1.560))], .014, .0265, MET)
    guard(p, [at(a, y) for a, y in ((-3, 1.668), (3, 1.668), (6, 1.640), (3, 1.626), (-3, 1.626), (-6, 1.640))], .012, .0305, MET)


def slab(p, pts, off0, off1, mt, inset=1.0):
    """A plate over the helmet: the outline `pts` pushed out from off0 to off1, its top `inset` smaller."""
    c = sum(pts, Vector()) / len(pts)
    out = (c - Vector((0, c.y, 0))).normalized()
    way = lambda q: (q - Vector((0, q.y, 0))).normalized() * .5 + out * .5
    p.loft([[q + way(q) * off0 for q in pts], [c + (q - c) * inset + way(q) * off1 for q in pts]], mt)


def band(p, s, upper, lower):
    """A metal bar over the cheek, bent with it, between two rows of (angle, height)."""
    rings = []
    for (a0, y0), (a1, y1) in zip(upper, lower):
        h = y0 - y1
        rings.append([at(s * a, y, o) for a, y, o in ((a0, y0, .006), (a0, y0 - h * .05, .0150), (a0, y0 - h * .22, .0178), (a1, y1 + h * .22, .0178), (a1, y1 + h * .05, .0150), (a1, y1, .006))])
    p.loft(rings, MET)


def guard(p, pts, off0, off1, mt):
    slab(p, pts, off0, off1 - .003, mt)
    slab(p, [sum(pts, Vector()) / len(pts) * .06 + q * .94 for q in pts], off1 - .0032, off1, mt, .9)


def ear(p, s):
    """Ear cup: eight-sided, a cushion, the cup, a plate with a slot."""
    c = Vector((0, 1.652, -.008))

    def eight(x, h, w):
        pts = [(h, w * .45), (h * .55, w), (-h * .55, w), (-h, w * .45), (-h, -w * .45), (-h * .55, -w), (h * .55, -w), (h, -w * .45)]
        return [c + Vector((s * x, a, b)) for a, b in pts]
    p.loft([eight(.088, .041, .031), eight(.106, .041, .031)], RUB)
    p.loft([eight(.106, .044, .034), eight(.117, .044, .034), eight(.124, .036, .026)], POL)
    p.loft([eight(.1235, .029, .019), eight(.1275, .027, .017)], MET)
    x0, x1 = sorted((s * .127, s * .1286))
    p.box(x0, x1, c.y - .004, c.y + .014, c.z - .0022, c.z + .0022, RUB)
    for y, z in ((.033, 0), (-.033, 0)):
        p.cyl((s * .120, c.y + y, c.z + z), (s * .1262, c.y + y, c.z + z), .0035, RUB, 6)


def collar():
    """Cloth round the neck, loose folds; its top stays inside the helmet."""
    p = Piece()
    table = [(1.452, .104, .062, .132), (1.470, .094, .058, .126), (1.490, .084, .060, .115), (1.508, .080, .066, .103), (1.524, .075, .068, .093), (1.542, .073, .072, .087), (1.590, .070, .072, .083)]
    rows = []
    for k, (y, w, f, b) in enumerate(table):
        bulge = .003 if k % 2 else -.001
        rows.append([ring(w, f, b, y + .004 * math.sin(math.radians(2 * a + 70 * k)) - .014 * max(0, math.cos(math.radians(a))) * (k < 3), a, bulge, 2) for a in range(0, 360, 12)])
    for r0, r1 in zip(rows, rows[1:]):
        c = (sum(r0, Vector()) + sum(r1, Vector())) / 60
        for i in range(30):
            p.face([r0[i], r0[(i + 1) % 30], r1[(i + 1) % 30], r1[i]], CLO, c, True)
    return p


for name, make in (("SM_Gear_Helmet", helmet), ("SM_Gear_Collar", collar)):
    q = make()
    export(q, name, OUT)
    print("PECA", name, "|", q.tris(), "triangulos |", [[round(v, 3) for v in b] for b in q.bounds()])
