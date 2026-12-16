"""REQ-08: trees, rocks, bush and log of the valley; container, tent, drums and camouflage net of the yard.
blender -b --factory-startup --python tools/models/req08_nature.py -- [out] [name filter]"""
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base_mats import *  # noqa: F403
from mathutils import Vector
from prop_kit import mat, piece, run
from shapes import leaf, ring, span

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "inbox", "REQ-08")
NEE = mat("M_Needles", "T_Nature_Needles", tile=(2.2, 1))
BRK = mat("M_Bark", "T_Nature_Bark", tile=1)
ROK = mat("M_Rock", "T_Nature_Rock", tile=1.5)
BOX = mat("M_Container", "T_Base_Container", tile=2)
TRP = mat("M_Tarp", "T_Base_Tarp", tile=2)
FRM = mat("M_Container_Frame", color=(.36, .41, .44))
GRY = mat("M_Container_Inside", color=(.52, .53, .51))
CUT = mat("M_Cut_Wood", color=(.64, .54, .41))
DOWN = -.4  # trees and rocks go into the ground

COLD, WARM = .25, .75  # where each green is in the needles texture


def needle_uv(hue, shift):
    """Crown faces keep to one of the two greens: u runs across the face, v along its slope."""
    def uv(q, n):
        side = Vector((n.z, 0, -n.x))
        side = side.normalized() if side.length > .01 else Vector((1, 0, 0))
        u = max(-.2, min(.2, Vector(q).dot(side) / 2.2 * .55))
        return hue + u, (q[1] + shift) / 1.0
    return uv


def pine(p, height, radius, layers, hues, seed):
    rnd = random.Random(seed)
    n = 12
    lean = (rnd.uniform(-.12, .12), rnd.uniform(-.12, .12))

    def mid(y):
        k = max(0, y / height) ** 1.5
        return lean[0] * k, lean[1] * k
    p.loft([ring(0, DOWN, 0, .27, .27, 8), ring(0, .25, 0, .205, .205, 8), ring(0, 1.9, 0, .19, .19, 8)], BRK, caps=(False, False), smooth=True)
    p.cyl((0, 1.9, 0), (*mid(height * .9)[:1], height * .9, mid(height * .9)[1]), .19, BRK, 5, r1=.03, caps="")
    bottom, step = 1.6, (height - 1.6) / (layers + .35)
    for k in range(layers):
        t = k / layers
        y = bottom + step * k
        r = radius * (1 - t) ** .85 * rnd.uniform(.92, 1.06) + .12
        top = height if k == layers - 1 else y + step * 1.55
        c, a = mid(y), mid(top)
        spin, uv = rnd.random(), needle_uv(hues[k % len(hues)], rnd.random())
        rim = []
        for i in range(n):  # branch tips far and low, gaps between them short and high
            tip = i % 2 == 0
            q, w = r * (rnd.uniform(.88, 1.1) if tip else rnd.uniform(.56, .70)), 2 * math.pi * (i + spin + rnd.uniform(-.16, .16)) / n
            rim.append((c[0] + q * math.cos(w), y + (rnd.uniform(0, .12) if tip else rnd.uniform(.22, .36)) * min(1, step), c[1] + q * math.sin(w)))
        apex, under = (a[0], top, a[1]), (c[0], y + step * .55, c[1])
        for i in range(n):
            j = (i + 1) % n
            p.face([rim[i], rim[j], apex], NEE, (c[0], y, c[1]), uv=uv)
            p.face([rim[i], rim[j], under], NEE, (c[0], y + 3, c[1]), uv=uv)


piece("SM_Nature_Pine_A", 350, (None, 9.4, None))(lambda p: pine(p, 9, 2.0, 8, (COLD,), 21))
piece("SM_Nature_Pine_B", 350, (None, 7.4, None))(lambda p: pine(p, 7, 1.75, 7, (WARM,), 34))
piece("SM_Nature_Pine_C", 350, (None, 5.4, None))(lambda p: pine(p, 5, 1.40, 5, (COLD, WARM), 47))


@piece("SM_Nature_Pine_Dead", 250, (None, 6.4, None))
def pine_dead(p):
    rnd = random.Random(5)
    line = [(0, DOWN, 0, .26), (0, .3, 0, .205), (.03, 1.9, .02, .18), (-.04, 3.8, .06, .12), (.06, 5.2, .02, .07), (.10, 6.0, .05, .02)]
    p.loft([ring(x, y, z, r, r, 8) for x, y, z, r in line], BRK, caps=(False, True), smooth=True)
    for k in range(10):
        y = 1.9 + k * .37
        a, L = k * 2.4 + rnd.uniform(-.4, .4), (1.25 - .085 * k) * rnd.uniform(.7, 1.1)
        d = (math.cos(a), math.sin(a))
        elbow = (d[0] * L * .6, y + rnd.uniform(-.05, .12), d[1] * L * .6)
        p.cyl((0, y, 0), elbow, .055 - .002 * k, BRK, 4, r1=.035, caps="")
        p.cyl(elbow, (d[0] * L, elbow[1] + rnd.uniform(.12, .35), d[1] * L), .035, BRK, 4, r1=.008, caps="")


def rock(p, w, h, d, seed, n=14, levels=6, top=.80):
    """Boulder with nearly straight sides; goes 0.4 m into the ground."""
    rnd = random.Random(seed)
    bump = [rnd.uniform(.86, 1.0) for _ in range(n)]  # the same big faces from bottom to top
    rings = []
    for k in range(levels):
        t = k / (levels - 1)
        y = DOWN + (h - DOWN) * t
        size = 1 if t < .62 else 1 - (1 - top) * ((t - .62) / .38) ** 1.6
        now = [b * rnd.uniform(.95, 1.02) for b in bump]

        def out(i):
            a = 2 * math.pi * i / n
            return now[i] / max(abs(math.cos(a)), abs(math.sin(a))) ** .6
        pts = ring(0, y, 0, w / 2 * size, d / 2 * size, n, f=out)
        wob = .06 * h * (k > 0)
        rings.append([[max(-w / 2, min(w / 2, x)), min(h, yy + rnd.uniform(-wob, wob * (k < levels - 1))), max(-d / 2, min(d / 2, z))] for x, yy, z in pts])
    for i, s, v in ((0, 1, w / 2), (0, -1, w / 2), (2, 1, d / 2), (2, -1, d / 2)):  # reach the asked size on the four sides
        q = max(rings[2], key=lambda q: s * q[i])
        q[i] = s * v
    p.loft(rings, ROK, caps=(False, False))
    peak = (rnd.uniform(-.1, .1) * w, h, rnd.uniform(-.1, .1) * d)
    last = rings[-1]
    for i in range(n):
        p.face([last[i], last[(i + 1) % n], peak], ROK, (0, 0, 0))


piece("SM_Nature_Rock_A", 250, (3.0, 1.50, 2.0))(lambda p: rock(p, 3.0, 1.10, 2.0, 3))
piece("SM_Nature_Rock_B", 250, (2.5, 2.60, 2.0))(lambda p: rock(p, 2.5, 2.20, 2.0, 9, top=.62))
piece("SM_Nature_Rock_C", 250, (.80, None, None))(lambda p: rock(p, .80, .50, .66, 6, n=9, levels=5, top=.6))


@piece("SM_Nature_Bush", 300, (1.60, None, 1.20), 0.06)
def bush(p):
    rnd = random.Random(13)
    uv = needle_uv(WARM, 0)
    rings = []
    for y, k in ((-.15, .70), (.18, .90), (.48, .92), (.70, .66), (.80, .25)):
        rings.append([(x, yy + rnd.uniform(-.05, .05), z) for x, yy, z in
                      ring(0, y, 0, .72 * k, .52 * k, 10, rnd.random() * .3, lambda i: rnd.uniform(.85, 1.08))])
    p.loft(rings, NEE, caps=(False, True), uv=uv)
    for k in range(104):  # leaves all over, never out of the asked size
        a, y = rnd.uniform(0, 6.283), rnd.uniform(.04, .78)
        r = (1 - (y / .95) ** 3) * .80 + .05
        x, z, L = .70 * r * math.cos(a), .50 * r * math.sin(a), rnd.uniform(.16, .26)
        yaw = a + rnd.uniform(-.7, .7)
        ex, ez = x + L * math.cos(yaw), z + L * math.sin(yaw)
        L *= min(1, max(.3, 1 - max(abs(ex) - .80, abs(ez) - .60, 0) / L * 1.5))
        leaf(p, (x, y, z), yaw, L, .15, min(.10, .90 - y), NEE, uv=uv)


@piece("SM_Nature_Log", 150, (3.0, None, None))
def log(p):
    rnd = random.Random(8)

    def cut(x, r, dy):
        return [(x, .30 + dy + q * math.sin(t), q * math.cos(t)) for q, t in
                [(r * rnd.uniform(.94, 1.04), 2 * math.pi * i / 10) for i in range(10)]]
    rings = [cut(-1.5, .395, 0), cut(-.5, .38, .01), cut(.6, .37, -.01), cut(1.5, .335, 0)]

    def along(q, n):  # bark plates run along the trunk
        return math.atan2(q[1] - .30, q[2]) * .39, q[0]
    p.loft(rings, BRK, caps=(False, False), smooth=True, uv=along)
    p.face(rings[0], CUT, (0, .3, 0))
    p.face(rings[-1], CUT, (0, .3, 0))
    for x, a, L in ((-.7, 1.1, .30), (.35, 2.4, .26), (.95, .5, .34)):
        d = (math.sin(a), math.cos(a))
        p.cyl((x, .30 + .30 * d[0], .30 * d[1]), (x + .10, min(.70, .30 + (.36 + L * .6) * d[0]), (.36 + L * .6) * d[1]), .06, BRK, 6, r1=.04, caps="1")


# ---------------------------------------------------------------- yard
X, Y, Z = 3.0, 2.60, 1.20


def container_frame(p):
    for sx in (-1, 1):
        for sz in (-1, 1):
            p.box(*span(sx * X, sx * (X - .16)), 0, Y, *span(sz * Z, sz * (Z - .16)), FRM, bevel=.012, flat="yY")
    for sz in (-1, 1):
        for y0, y1 in ((.02, .18), (Y - .12, Y - .005)):
            p.box(-X + .16, X - .16, y0, y1, *span(sz * (Z - .005), sz * (Z - .10)), FRM, skip="xX")


def lock_bars(p, x, s, z0, z1, along=0):
    """Two upright bars with handles on a door leaf lying on the plane x (facing s) from z0 to z1."""
    for k in (.25, .75):
        z = z0 + (z1 - z0) * k
        p.cyl((x + s * .03, .24, z), (x + s * .03, Y - .18, z), .018, STL, 6, caps="")
        p.box(*span(x + s * .045, x + s * .06), 1.12, 1.16, z - .02, z + .22, STL)


@piece("SM_Base_Container", 400, (6.0, 2.60, 2.40))
def container(p):
    container_frame(p)
    p.box(-X + .05, X - .10, .10, Y - .04, -Z + .04, Z - .04, BOX)
    for s in (-1, 1):  # doors at +X
        z0, z1 = span(s * .015, s * (Z - .16))
        p.box(X - .10, X - .05, .16, Y - .12, z0, z1, BOX, bevel=.01, flat="x", skip="x", off=(.5 * s, 0))
        lock_bars(p, X - .05, 1, z0, z1 - .05)
    for x in (-X, X):
        for y0, y1 in ((.02, .15), (Y - .11, Y - .005)):
            s = 1 if x > 0 else -1
            p.box(*span(x - s * .005, x - s * .12), y0, y1, -Z + .16, Z - .16, FRM, skip="zZ")


@piece("SM_Base_Container_Open", 600, (6.0, 2.60, 2.40))
def container_open(p):
    container_frame(p)
    out, inn, f, c = Z - .04, Z - .20, .16, Y - .20  # walls near 0.20 m: the automatic collision sees them
    x0, x1 = -X + .04, X - .02
    for s in (-1, 1):
        p.box(x0, x1, .10, Y - .04, *span(s * out, s * (out - .01)), BOX, skip=("z" if s > 0 else "Z") + "yY")
        p.face([(x0 + .20, f, s * inn), (x1, f, s * inn), (x1, c, s * inn), (x0 + .20, c, s * inn)], GRY, (0, 1, s * 9))
        p.face([(x1, f, s * inn), (x1, c, s * inn), (x1, c, s * out), (x1, f, s * out)], FRM, (0, 1, s))
    p.face([(x0, .10, -out), (x0, .10, out), (x0, Y - .04, out), (x0, Y - .04, -out)], BOX, (0, 1, 0))
    p.face([(x0 + .20, f, -inn), (x0 + .20, f, inn), (x0 + .20, c, inn), (x0 + .20, c, -inn)], GRY, (-9, 1, 0))
    p.face([(x0, Y - .04, -out), (x1, Y - .04, -out), (x1, Y - .04, out), (x0, Y - .04, out)], BOX, (0, 0, 0))
    p.face([(x0 + .20, c, -inn), (x1, c, -inn), (x1, c, inn), (x0 + .20, c, inn)], GRY, (0, 9, 0))
    p.face([(x1, c, -out), (x1, c, out), (x1, Y - .04, out), (x1, Y - .04, -out)], FRM, (0, 2, 0))
    p.box(x0, x1, .03, f, -inn - .02, inn + .02, WOD, skip="x")
    for y0, y1 in ((.02, .15), (Y - .11, Y - .005)):
        p.box(-X + .005, -X + .12, y0, y1, -Z + .16, Z - .16, FRM, skip="zZ")
    for s in (-1, 1):  # leaves folded back against the sides
        z = s * (Z + .002)
        p.box(1.88, X - .02, .16, Y - .12, *span(z, z + s * .022), BOX, off=(.3, 0))
        for x in (2.15, 2.72):
            p.bar((x, .24, z + s * .034), (x, Y - .18, z + s * .034), .026, STL)
            p.box(x - .20, x + .02, 1.12, 1.16, *span(z + s * .046, z + s * .054), STL, skip="z" if s > 0 else "Z")


@piece("SM_Base_Tent", 600, (6.0, 2.80, 4.0))
def tent(p):
    h, r, w, t, L = 1.75, 2.75, 1.97, .20, 2.95  # eave, ridge, half width, cloth, half length

    def roof_at(z, dy=0.0):
        return h + (r - h) * (1 - abs(z) / w) - dy
    # sides and roof in one bent cloth, inside and outside
    shell = [(0, w), (h, w), (r, 0), (h, -w), (0, -w)]
    lining = [(0, w - t), (h - .10, w - t), (r - .12, 0), (h - .10, -w + t), (0, -w + t)]
    for a, b in zip(shell, shell[1:]):
        p.face([(-L, a[0], a[1]), (L, a[0], a[1]), (L, b[0], b[1]), (-L, b[0], b[1])], TRP, (0, .5, 0))
    for a, b in zip(lining, lining[1:]):
        p.face([(-L + t, a[0], a[1]), (L - t, a[0], a[1]), (L - t, b[0], b[1]), (-L + t, b[0], b[1])], CAN, (0, (a[0] + b[0]) * 3, (a[1] + b[1]) * 4))
    # ends with the opening, 1.40 x 2.10 m
    o, e = .70, 2.10
    for s in (-1, 1):
        for side in (-1, 1):
            panel = [(0, side * o), (0, side * w), (h, side * w), (roof_at(o), side * o)]
            for x, m, back in ((s * L, TRP, 0), (s * (L - t), CAN, s * 9)):
                p.face([(x, y, z) for y, z in panel], m, (back, 1, 0))
            p.face([(s * L, 0, side * o), (s * (L - t), 0, side * o), (s * (L - t), e, side * o), (s * L, e, side * o)], TRP, (0, 1, side * 9))
            p.cyl((s * L, .02, side * (o + .10)), (s * L, e, side * (o + .10)), .075, CAN, 8, caps="1")  # rolled flap
        top = [(e, -o), (roof_at(o), -o), (r, 0), (roof_at(o), o), (e, o)]
        for x, m, back in ((s * L, TRP, 0), (s * (L - t), CAN, s * 9)):
            p.face([(x, y, z) for y, z in top], m, (back, 2, 0))
        p.face([(s * L, e, -o), (s * L, e, o), (s * (L - t), e, o), (s * (L - t), e, -o)], TRP, (0, 9, 0))
    for x in (-L, -1.0, 1.0, L):  # raised bands over the frame
        x0, x1 = x - .05, x + .05
        band = [(0, w + .03), (h + .01, w + .03), (r + .05, 0), (h + .01, -w - .03), (0, -w - .03)]
        for (a, b), (c, d) in zip(zip(band, band[1:]), zip(shell, shell[1:])):
            p.face([(x0, a[0], a[1]), (x1, a[0], a[1]), (x1, b[0], b[1]), (x0, b[0], b[1])], CAN, (x, .5, 0))
            for q, back in ((x0, 9), (x1, -9)):
                p.face([(q, a[0], a[1]), (q, b[0], b[1]), (q, d[0], d[1]), (q, c[0], c[1])], CAN, (x + back, 1, 0))
    for s in (-1, 1):
        for x in (-2.0, 0, 2.0):  # closed window flaps
            p.box(x - .40, x + .40, .85, 1.40, *span(s * w, s * (w + .02)), CAN, skip="z" if s > 0 else "Z")
        p.box(-L + .05, L - .05, 0, .10, *span(s * w, s * (w + .025)), DRK, skip=("z" if s > 0 else "Z") + "y")


@piece("SM_Base_Barrels", 400, (1.20, .90, None))
def barrels(p):
    n = 10
    for (x, z), m in (((-.31, -.18), MET), ((.31, -.16), BOX), ((.02, .36), MET)):
        with p.at((x, 0, z), ry=x * 70):
            p.cyl((0, 0, 0), (0, .88, 0), .275, m, n, caps="")
            for y in (.30, .60):
                p.cyl((0, y - .02, 0), (0, y, 0), .275, m, n, r1=.292, caps="1")
            p.cyl((0, .88, 0), (0, .90, 0), .288, DRK, n, caps="1")
            p.cyl((.15, .90, 0), (.15, .915, 0), .035, STL, 4, caps="1")


@piece("SM_Base_Camo_Net", 400, (5.0, 2.60, 5.0))
def camo_net(p):
    rnd = random.Random(17)
    n, g = 8, {}
    for i in range(n + 1):
        for j in range(n + 1):
            u, v = i / n * 2 - 1, j / n * 2 - 1
            poles = max(0, 1 - min(math.hypot(u - a * .75, v - b * .75) for a in (-1, 1) for b in (-1, 1)) / .55)
            y = 2.16 + .42 * poles ** 1.3 - .10 * (1 - max(abs(u), abs(v))) + rnd.uniform(-.03, .03)
            if i in (0, n) or j in (0, n):  # the edge hangs
                y = 1.62 + .20 * poles + rnd.uniform(-.05, .05)
            g[i, j] = (2.5 * u * (1 if abs(u) < 1 else rnd.uniform(.985, 1)), min(y, 2.6), 2.5 * v * (1 if abs(v) < 1 else rnd.uniform(.985, 1)))
    under = {k: (q[0] * .985, q[1] - .03, q[2] * .985) for k, q in g.items()}

    def flat(q, _n):
        return q[0] / 2, q[2] / 2
    for i in range(n):
        for j in range(n):
            k = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
            for tri in ((0, 1, 2), (0, 2, 3)) if (i + j) % 2 else ((0, 1, 3), (1, 2, 3)):
                p.face([g[k[t]] for t in tri], TRP, (0, -20, 0), uv=flat)
                p.face([under[k[t]] for t in tri], TRP, (0, 30, 0), uv=flat)
    for a in (-1, 1):
        for b in (-1, 1):
            p.cyl((a * 1.875, 0, b * 1.875), (a * 1.875, 2.60, b * 1.875), .10, WOD, 8, r1=.09, caps="1", grain=1)


if __name__ == "__main__":
    run(OUT)
