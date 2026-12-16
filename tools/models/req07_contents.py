"""REQ-07: what goes inside and on top of each building. Pivot mid-base, front -Z. (E) hides, (J) is taken or used.
blender -b --factory-startup --python tools/models/req07_contents.py -- [out] [name filter]"""
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base_mats import *  # noqa: F403
from prop_kit import mat, piece, run

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "inbox", "REQ-07")
ORE = mat("M_Ore", "T_Base_Ore", tile=1)
LEF = mat("M_Leaf", "T_Base_Leaf", tile=1)
MAP = mat("M_Map", "T_Base_Map", tile=1)
TEAL = mat("M_Ore_Lump", color=(.16, .56, .55))
WHT = mat("M_Ceramic", color=(.78, .78, .75))
CLO = mat("M_Blanket", color=(.36, .41, .34))
UNI = mat("M_Uniform", color=(.52, .50, .35))
SAK = mat("M_Sack", color=(.74, .67, .52))
BOX = mat("M_Carton", color=(.62, .50, .36))
FLO = mat("M_Flower", color=(.72, .26, .66))
SOI = mat("M_Soil", color=(.26, .21, .17))
FOL = mat("M_Folder", color=(.78, .46, .20))
SCR = mat("M_Screen", color=(.20, .27, .31))


def span(a, b):
    return (a, b) if a < b else (b, a)


def ring(cx, cy, cz, rx, rz, n, spin=0.0, f=None):
    """Horizontal ring of points."""
    out = []
    for i in range(n):
        t = 2 * math.pi * (i + spin) / n
        k = f(i) if f else 1
        out.append((cx + rx * k * math.cos(t), cy, cz + rz * k * math.sin(t)))
    return out


# ---------------------------------------------------------------- Command
@piece("SM_Base_Antenna", 800, (None, 6.0, None))
def antenna(p):
    p.box(-.28, .28, 0, .04, -.28, .28, STL, bevel=.01, flat="y")
    h, r = 4.6, .15
    q = [(-r, -r), (r, -r), (r, r), (-r, r)]
    for x, z in q:
        p.bar((x, .04, z), (x, h, z), .04, STL, caps="1")
    n = 6
    for k in range(n):
        y0, y1 = .04 + (h - .04) * k / n, .04 + (h - .04) * (k + 1) / n
        for i in range(4):
            a, b = q[i], q[(i + 1) % 4]
            if k % 2:
                a, b = b, a
                p.bar((a[0], y1 - .04, a[1]), (b[0], y1 - .04, b[1]), .022, STL)
            p.bar((a[0], y0, a[1]), (b[0], y1 - .02, b[1]), .022, STL)
    p.cyl((0, h - .25, 0), (0, 6.0, 0), .03, STL, 8, r1=.012)
    for y, w in ((5.0, .55), (5.3, .42), (5.6, .30)):  # short crossed bars
        p.bar((-w, y, 0), (w, y, 0), .022, STL, caps="01")
    with p.at((0, 3.55, -.16), rx=14):  # round dish looking to -Z
        p.cyl((0, 0, 0), (0, 0, -.16), .05, DRK, 8, caps="")
        n, prof = 16, [(.05, -.16), (.30, -.21), (.52, -.34)]
        for (r0, z0), (r1, z1) in zip(prof, prof[1:]):
            for d in (0, .015):
                p.cyl((0, 0, z0 + d), (0, 0, z1 + d), r0, WHT, n, r1=r1, caps="")
        p.cyl((0, 0, -.16), (0, 0, -.165), .05, WHT, 8, caps="1")
        p.cyl((0, 0, -.165), (0, 0, -.52), .012, DRK, 5, caps="")
        p.cyl((0, 0, -.50), (0, 0, -.56), .04, DRK, 8)
    for a in (45, 135, 225, 315):  # short guy ropes
        t = math.radians(a)
        x, z = 1.1 * math.cos(t), 1.1 * math.sin(t)
        p.bar((.14 * math.cos(t), 3.0, .14 * math.sin(t)), (x, .05, z), .02, DRK)
        p.box(x - .07, x + .07, 0, .07, z - .07, z + .07, CON, skip="y")


@piece("SM_Base_Table_Map", 300, (2.40, 1.0, 1.20))
def table(p):
    p.box(-1.12, 1.12, 0, .07, -.52, .52, DRK, skip="yY")
    p.box(-1.16, 1.16, .07, .93, -.56, .56, MET, bevel=.015, flat="Y", skip="Y")
    p.box(-1.20, 1.20, .93, 1.0, -.60, .60, WOD, bevel=.012, grain=0)
    for s in (-1, 1):
        back = "z" if s > 0 else "Z"
        for k in range(3):
            x = -1.10 + k * .74
            p.box(x, x + .71, .14, .86, *span(s * .56, s * .575), MET, skip=back, off=(k * .3, .4))
            p.box(x + .27, x + .44, .76, .785, *span(s * .575, s * .595), STL, skip=back)


@piece("SM_Base_Map", 20, (1.50, None, 1.0))
def map_sheet(p):
    def uv(q, n):  # the sheet is read from the front (-Z) side
        return (.5 - q[0] / 1.5, .5 + q[2]) if n.y > .5 else (0, 0)
    p.box(-.75, .75, 0, .012, -.5, .5, MAP, skip="y", uv=uv)


@piece("SM_Base_Desk_Radio", 600, (1.60, .90, .70))
def desk_radio(p):
    for x0, x1 in ((-.80, -.38), (.38, .80)):
        p.box(x0, x1, 0, .66, -.30, .35, MET, bevel=.01, flat="yY", skip="yY")
        for y in (.06, .26, .46):
            p.box(x0 + .03, x1 - .03, y, y + .17, -.312, -.30, MET, skip="Z", off=(y, x0))
            p.box(x0 + .15, x1 - .15, y + .12, y + .14, -.325, -.312, STL, skip="Z")
    p.box(-.38, .38, .20, .66, .31, .35, MET, skip="xX")
    p.box(-.80, .80, .66, .70, -.35, .35, WOD, bevel=.008, grain=0)
    # console: face leaning back, dark screens and a radio
    p.extrude([(.70, -.02), (.70, .33), (.90, .33), (.90, .12)], 0, -.78, .78, MET)
    with p.at((0, .80, .05), rx=math.degrees(math.atan2(.14, .20))):
        for x0, x1 in ((-.74, -.44), (-.41, -.11)):
            p.box(x0, x1, -.10, .10, -.014, 0, DRK, bevel=.006, flat="Z", skip="Z")
            p.box(x0 + .02, x1 - .02, -.08, .08, -.017, -.014, SCR, skip="Z")
        p.box(-.07, .74, -.10, .10, -.02, 0, DRK, bevel=.006, flat="Z", skip="Z")
        p.box(.05, .30, 0, .07, -.024, -.02, AMB, skip="Z")
        for k in range(5):
            p.cyl((k * .085, -.05, -.02), (k * .085, -.05, -.04), .024, STL, 8, caps="1")
        p.cyl((.60, 0, -.02), (.60, 0, -.026), .08, STL, 12, caps="1")
    p.box(-.20, .20, .70, .722, -.27, -.12, DRK, skip="y")  # keyboard
    p.cyl((.42, .70, -.20), (.42, .715, -.20), .05, DRK, 10, caps="1")  # microphone
    p.bar((.42, .715, -.20), (.42, .83, -.23), .014, DRK)
    p.cyl((.42, .82, -.225), (.42, .87, -.25), .022, STL, 8)


# ---------------------------------------------------------------- Dorm
@piece("SM_Base_Bunk", 500, (2.0, 1.90, .90))
def bunk(p):
    for s in (-1, 1):  # closed ends and closed back: hides someone standing behind it
        p.box(*span(s * 1.0, s * .95), 0, 1.90, -.45, .45, MET, bevel=.015, flat="y")
    p.box(-.95, .95, 0, 1.86, .41, .445, MET, skip="xX")
    for y in (.30, 1.26):
        p.box(-.95, .95, y, y + .10, -.44, .41, MET, skip="xXZ")
        p.box(-.93, .93, y + .10, y + .24, -.43, .40, CAN, bevel=.04, flat="y", skip="y")
        p.box(-.40, .935, y + .20, y + .262, -.437, .403, CLO, bevel=.03, flat="y", skip="y")
        p.box(-.88, -.52, y + .24, y + .33, -.30, .28, WHT, bevel=.04, flat="y", skip="y")
    for x0, x1 in ((-.94, -.01), (.01, .94)):  # drawers under the lower bed
        p.box(x0, x1, .03, .28, -.43, .41, MET, skip="Z")
        c = (x0 + x1) / 2
        p.box(c - .10, c + .10, .17, .20, -.447, -.43, STL, skip="Z")
    p.box(-.95, .30, 1.60, 1.64, -.44, -.40, STL, skip="xX")  # rail
    p.box(.26, .30, 1.36, 1.60, -.44, -.40, STL, skip="yY")
    for x in (.50, .86):
        p.bar((x, .40, -.43), (x, 1.66, -.43), .035, STL, caps="1")
    for y in (.62, .90, 1.16):
        p.bar((.51, y, -.43), (.85, y, -.43), .03, STL)


@piece("SM_Base_Locker", 150, (.90, 2.0, .50))
def locker(p):
    p.box(-.45, .45, 0, 2.0, -.23, .25, MET, bevel=.01, flat="y")
    for s in (-1, 1):
        x0, x1 = span(s * .012, s * .43)
        c = (x0 + x1) / 2
        p.box(x0, x1, .10, 1.95, -.24, -.23, MET, skip="Z", off=(s * .4, 0))
        for y in (1.62, 1.69, 1.76):
            p.box(c - .12, c + .12, y, y + .025, -.244, -.24, DRK, skip="Z")
        p.box(s * .06 - .012, s * .06 + .012, .95, 1.12, -.25, -.24, STL, skip="Z")


@piece("SM_Base_Uniform", 400, (None, 1.15, None))
def uniform(p):
    def body(y, rx, rz):
        return ring(0, y, 0, rx, rz, 10)
    p.loft([body(.46, .235, .075), body(.66, .225, .075), body(.86, .25, .085), body(.98, .22, .07), body(1.03, .07, .05)],
           UNI, smooth=True)
    for s in (-1, 1):
        p.cyl((s * .20, .96, 0), (s * .33, .72, -.01), .062, UNI, 8, r1=.052, caps="0")
        p.cyl((s * .33, .72, -.01), (s * .35, .47, -.03), .052, UNI, 8, r1=.042)
        p.loft([ring(s * .085, 0, 0, .062, .055, 8), ring(s * .09, .46, 0, .085, .065, 8)], CLO, smooth=True, caps=(True, False))
        for y, z in ((.78, -.098), (.55, -.092)):  # pockets
            p.box(*span(s * .05, s * .17), y, y + .10, z, -.06, UNI, skip="Z")
    p.box(-.232, .232, .675, .71, -.08, .08, DRK, bevel=.03, flat="yY", skip="yY")
    p.box(-.03, .03, .67, .715, -.095, -.07, STL, skip="Z")
    for s in (-1, 1):  # hanger and its hook
        p.bar((s * .20, .985, 0), (0, 1.05, 0), .018, WOD)
    hook = [(0, 1.04, 0), (0, 1.09, 0), (.03, 1.11, 0), (.025, 1.14, 0), (-.01, 1.145, 0), (-.03, 1.12, 0)]
    for a, b in zip(hook, hook[1:]):
        p.bar(a, b, .01, STL, caps="1")


def oval(y, rx, z0, z1, n=12):
    return ring(0, y, (z0 + z1) / 2, rx, (z1 - z0) / 2, n)


@piece("SM_Base_Toilet", 300)
def toilet(p):
    p.loft([oval(0, .12, -.18, .20), oval(.18, .11, -.16, .20), oval(.36, .185, -.34, .16), oval(.40, .19, -.35, .16)],
           WHT, smooth=True, caps=(False, False))
    a, b, c = oval(.40, .19, -.35, .16), oval(.40, .13, -.29, .10), oval(.28, .08, -.22, .05)
    for i in range(12):
        j = (i + 1) % 12
        p.face([a[i], a[j], b[j], b[i]], WHT, (0, 0, 0))
        p.face([b[i], b[j], c[j], c[i]], WHT, (b[i][0] * 9, .34, b[i][2] * 9))
    p.face(c, SCR, (0, 0, -.1))
    p.box(-.19, .19, .40, .43, .10, .16, WHT, skip="y")
    p.box(-.20, .20, .38, .76, .16, .34, WHT, bevel=.02)
    p.box(-.21, .21, .76, .79, .15, .35, WHT, bevel=.01, flat="y")
    p.cyl((0, .79, .25), (0, .80, .25), .025, STL, 8, caps="1")


@piece("SM_Base_Sink", 300)
def sink(p):
    p.loft([oval(0, .10, -.05, .14), oval(.62, .075, -.04, .12), oval(.70, .16, -.12, .20)], WHT, smooth=True, caps=(False, False))
    under = [(-.18, -.14), (.18, -.14), (.18, .20), (-.18, .20)]
    rim = [(-.28, -.22), (.28, -.22), (.28, .22), (-.28, .22)]
    bowl = [(-.22, -.17), (.22, -.17), (.22, .10), (-.22, .10)]
    deep = [(x * .6, z * .6) for x, z in bowl]

    def lift(pts, y):
        return [(x, y, z) for x, z in pts]
    p.loft([lift(under, .70), lift(rim, .78), lift(rim, .86)], WHT, caps=(True, False))
    o, i, d = lift(rim, .86), lift(bowl, .86), lift(deep, .76)
    for k in range(4):
        m = (k + 1) % 4
        p.face([o[k], o[m], i[m], i[k]], WHT, (0, 0, 0))
        mid = [(a + b) / 2 for a, b in zip(i[k], i[m])]
        p.face([i[k], i[m], d[m], d[k]], WHT, (mid[0] * 9, .8, mid[2] * 9 + .3))
    p.face(d, WHT, (0, 0, 0))
    p.cyl((0, .761, -.02), (0, .765, -.02), .022, DRK, 8, caps="1")
    p.cyl((0, .86, .16), (0, 1.0, .16), .018, STL, 8, caps="1")
    p.bar((0, .985, .16), (0, .955, .02), .022, STL, caps="1")
    for s in (-1, 1):
        p.cyl((s * .10, .86, .16), (s * .10, .91, .16), .022, STL, 6, caps="1")


# ---------------------------------------------------------------- Greenhouse
def leaf(p, base, yaw, length, width, rise, mt=None):
    """Bent leaf: two triangles up, two down to the tip."""
    c, s = math.cos(yaw), math.sin(yaw)

    def at(along, side, up):
        return base[0] + c * along - s * side, base[1] + up, base[2] + s * along + c * side
    m, w, under = length * .5, width / 2, (base[0], base[1] - 9, base[2])
    p.face([at(0, 0, 0), at(m, -w, rise), at(m, w, rise)], mt or LEF, under)
    p.face([at(m, -w, rise), at(length, 0, rise * .6), at(m, w, rise)], mt or LEF, under)


@piece("SM_Base_Planter", 1200, (3.60, 1.10, .90))
def planter(p):
    for s in (-1, 1):
        for k in range(2):
            y = .01 + k * .245
            p.box(-1.80, 1.80, y, y + .235, *span(s * .45, s * .41), WOD, grain=0, off=(k * .4 + s, k * .3))
            p.box(*span(s * 1.795, s * 1.755), y, y + .235, -.41, .41, WOD, skip="zZ", grain=2, off=(k * .7, k * .3))
    p.box(-1.78, 1.78, 0, .44, -.43, .43, SOI, skip="y")
    rnd = random.Random(11)
    nx, nz, g = 14, 4, {}  # dense dark mass: this is what hides
    for i in range(nx + 1):
        for j in range(nz + 1):
            rim = i in (0, nx) or j in (0, nz)
            a, b = (0, 0) if rim else (rnd.uniform(-.06, .06), rnd.uniform(-.04, .04))
            g[i, j] = (-1.70 + 3.4 * i / nx + a, rnd.uniform(.84, .92) if rim else rnd.uniform(.94, 1.05), -.39 + .78 * j / nz + b)
    for i in range(nx):
        for j in range(nz):
            p.face([g[i, j], g[i + 1, j], g[i + 1, j + 1]], LEF, (0, 0, 0))
            p.face([g[i, j], g[i + 1, j + 1], g[i, j + 1]], LEF, (0, 0, 0))

    def low(v):
        return v[0] * .985, .44, v[2] * .95
    for a, b in [(g[i, j], g[i + 1, j]) for j in (0, nz) for i in range(nx)] + [(g[i, j], g[i, j + 1]) for i in (0, nx) for j in range(nz)]:
        p.face([a, b, low(b), low(a)], LEF, (0, .7, 0))
    for k in range(400):  # big leaves, kept within the box so nobody gets stuck on them
        length = rnd.uniform(.16, .27)
        if k % 2:
            x, z, y = rnd.uniform(-1.55, 1.55), rnd.uniform(-.20, .20), rnd.uniform(.90, .99)
            yaw, rise = rnd.uniform(0, 6.28), rnd.uniform(.04, .10)
        else:
            s = rnd.choice((-1, 1))
            x, z, y = rnd.uniform(-1.55, 1.55), s * .34, rnd.uniform(.50, .86)
            yaw, rise = s * math.pi / 2 + rnd.uniform(-1.2, 1.2), rnd.uniform(.02, .09)
            length = min(length, .11 / max(.35, abs(math.sin(yaw))))
        leaf(p, (x, y, z), yaw, length, max(.12, length * .62), rise)


@piece("SM_Base_Planter_Sleep", 400)
def planter_sleep(p):
    n = 12
    p.cyl((0, 0, 0), (0, .30, 0), .17, CON, n, r1=.23, caps="")
    p.cyl((0, .30, 0), (0, .35, 0), .25, CON, n)
    p.cyl((0, .351, 0), (0, .354, 0), .21, SOI, n, caps="1")
    for k in range(16):
        up = k > 7
        a = 2 * math.pi * k / 8 + .4 * up
        leaf(p, (.03 * math.cos(a), .36 + .09 * up, .03 * math.sin(a)), a, .34 - .06 * up, .15, .12 + .10 * up)
    for x, z, h, r, t in ((0, 0, .92, .15, 0), (.10, .06, .76, .11, .5), (-.10, -.05, .70, .10, 1)):
        p.bar((x * .2, .35, z * .2), (x, h - .02, z), .022, LEF)
        for k in range(7):  # petals up and out, one vivid colour
            leaf(p, (x, h - .03, z), 2 * math.pi * k / 7 + t, r, r * .8, .05, FLO)
        p.cyl((x, h - .02, z), (x, h + .035, z), .03, YEL, 6, r1=.015, caps="1")


# ---------------------------------------------------------------- Generator
@piece("SM_Base_Generator", 1200, (3.0, 1.90, 1.80))
def generator(p):
    for s in (-1, 1):
        p.box(-1.50, 1.50, 0, .16, *span(s * .84, s * .62), DRK, bevel=.015, flat="y")
    p.box(-1.46, 1.46, .05, .16, -.62, .62, DRK, skip="yYzZ")
    p.box(-1.44, 1.44, .16, 1.74, -.82, .82, MET, bevel=.05, flat="y", skip="y")
    p.box(-1.48, 1.48, .16, .26, -.86, .86, MET, bevel=.01, flat="y", off=(.5, .5))
    for s in (-1, 1):
        back = "z" if s > 0 else "Z"
        for x0, x1, vents in ((-.62, -.02, 1), (.02, .62, 1), (.68, 1.30, 0)):
            p.box(x0, x1, .34, 1.62, *span(s * .82, s * .84), MET, bevel=.01, flat=back, skip=back, off=(x0, .2))
            p.box(x1 - .09, x1 - .05, .90, 1.06, *span(s * .84, s * .865), STL, skip=back)
            if vents:
                p.box(x0 + .10, x1 - .12, .48, .84, *span(s * .84, s * .845), DRK, skip=back)
                for k in range(5):
                    y = .50 + k * .07
                    p.box(x0 + .10, x1 - .12, y, y + .03, *span(s * .845, s * .865), MET, skip=back)
    # control panel on the front (-Z)
    p.box(-1.32, -.70, .60, 1.55, -.86, -.82, DRK, bevel=.01, flat="Z", skip="Z")
    p.box(-1.24, -.98, 1.28, 1.46, -.868, -.86, SCR, skip="Z")
    for x in (-.88, -.79):
        p.cyl((x, 1.38, -.86), (x, 1.38, -.873), .035, WHT, 8, caps="1")
    for k in range(4):
        p.cyl((-1.20 + k * .13, 1.12, -.86), (-1.20 + k * .13, 1.12, -.88), .025, (RED, YEL, STL, STL)[k], 8, caps="1")
    p.box(-1.24, -.78, .70, .96, -.875, -.86, MET, skip="Z")
    p.box(-1.32, -.70, .34, 1.62, .82, .84, MET, bevel=.01, flat="z", skip="z")
    # radiator at +X, cable box at -X
    p.box(1.44, 1.455, .36, 1.60, -.66, .66, DRK, skip="x")
    for k in range(8):
        z = -.60 + k * .16
        p.box(1.455, 1.49, .36, 1.60, z, z + .05, MET, skip="x")
    p.box(-1.50, -1.44, .40, .95, -.35, .35, STL, bevel=.01, flat="X", skip="X")
    for z in (-.18, 0, .18):  # thick cables down to the floor
        p.cyl((-1.49, .41, z), (-1.49, 0, z), .025, DRK, 6, caps="")
    # roof: exhaust and lifting eyes
    p.cyl((.95, 1.74, .35), (.95, 1.84, .35), .13, STL, 10, caps="1")
    p.cyl((.95, 1.84, .35), (.95, 1.90, .35), .08, DRK, 10, caps="1")
    p.box(-.60, .40, 1.74, 1.79, -.40, .40, MET, bevel=.015, flat="y", skip="y", off=(.3, .3))
    for x in (-1.1, 1.25):
        p.box(x - .10, x + .10, 1.74, 1.82, -.02, .02, STL, skip="y")


@piece("SM_Base_Generator_Switch", 150, (.40, .60, None))
def switch(p):
    """For the wall: the back is at z = 0 and the box comes out to -Z; pivot at the bottom of the box."""
    p.box(-.20, .20, 0, .60, -.14, 0, MET, bevel=.012, flat="Z")
    p.box(-.16, .16, .05, .55, -.15, -.14, DRK, skip="Z")
    p.box(-.13, .13, .42, .52, -.154, -.15, YEL, skip="Z")
    for s in (-1, 1):
        p.cyl((s * .11, .16, -.15), (s * .11, .16, -.175), .03, STL, 6, caps="1")
        p.bar((s * .11, .16, -.17), (s * .11, .34, -.23), .025, STL)
    p.cyl((-.14, .345, -.232), (.14, .345, -.232), .028, RED, 6)
    p.cyl((0, .47, -.154), (0, .47, -.164), .03, AMB, 6, caps="1")


@piece("SM_Base_Chimney", 200, (None, 3.0, None))
def chimney(p):
    p.box(-.30, .30, 0, .14, -.30, .30, STL, bevel=.02, flat="y")
    p.cyl((0, .14, 0), (0, .30, 0), .25, STL, 10, r1=.185, caps="")
    p.cyl((0, .14, 0), (0, 2.72, 0), .17, MET, 10, caps="1")
    for y in (1.05, 1.95):
        p.cyl((0, y, 0), (0, y + .06, 0), .19, STL, 10, caps="1")
    for k in range(3):
        x, z = .12 * math.cos(2 * math.pi * k / 3), .12 * math.sin(2 * math.pi * k / 3)
        p.bar((x, 2.70, z), (x, 2.86, z), .025, STL)
    p.cyl((0, 2.85, 0), (0, 3.0, 0), .28, STL, 10, r1=.02, caps="0")


@piece("SM_Base_FuelTank", 500, (3.0, 1.90, 1.50))
def tank(p):
    # low concrete basin closes the gap under the tank: it hides someone crouched
    for s in (-1, 1):
        p.box(-1.50, 1.50, 0, .60, *span(s * .75, s * .63), CON, bevel=.02, flat="y")
        p.box(*span(s * 1.49, s * 1.37), 0, .58, -.63, .63, CON, skip="zZy")
    p.box(-1.37, 1.37, .02, .04, -.63, .63, DRK, skip="xXzZy")
    n, y, r = 20, 1.12, .62
    p.cyl((-1.30, y, 0), (1.30, y, 0), r, MET, n, caps="")
    for s in (-1, 1):
        p.cyl((s * 1.30, y, 0), (s * 1.42, y, 0), r, MET, n, r1=.46, caps="1")
        p.box(s * .85 - .06, s * .85 + .06, .04, .72, -.50, .50, STL, skip="yY")
        p.cyl((s * .85 - .05, y, 0), (s * .85 + .05, y, 0), r + .015, STL, n)
    p.cyl((.20, y + r - .03, 0), (.20, 1.82, 0), .20, STL, 12, caps="1")
    p.cyl((.20, 1.82, 0), (.20, 1.90, 0), .06, RED, 8, caps="1")
    p.cyl((-.50, y + r - .03, 0), (-.50, 1.88, 0), .035, STL, 8, caps="1")
    p.box(-.30, .30, 1.0, 1.24, -.635, -.58, YEL, skip="Z")  # plain plate, nothing written


# ---------------------------------------------------------------- Mine
@piece("SM_Base_Mine_Entrance", 800, (6.0, 4.50, 2.50))
def mine_entrance(p):
    b = 1.25
    for s in (-1, 1):  # side blocks, front leaning a little
        back = "xX"
        p.extrude([(0, -b), (0, b), (4.5, b), (4.5, -b + .35), (3.4, -b + .20)], 0, *span(s * 3.0, s * 2.1), CON)
        for z in (-b + .30, .10):
            p.box(*span(s * 2.1, s * 1.8), 0, 3.1, z, z + .30, MET, bevel=.02, flat="yY" + back, skip="yY")
            p.extrude([(s * 1.8, 2.5), (s * 1.8, 3.1), (s * 1.2, 3.1)], 2, z + .08, z + .22, MET)
    p.extrude([(3.4, -b + .20), (3.4, b), (4.5, b), (4.5, -b + .35)], 0, -2.1, 2.1, CON, caps=False)
    p.box(-2.25, 2.25, 3.37, 3.75, -b, -b + .32, CON, bevel=.03)
    for z in (-b + .30, .10):
        p.box(-2.1, 2.1, 3.1, 3.39, z, z + .30, MET, skip="xX")
    p.box(-2.1, 2.1, 0, 3.4, .62, b - .01, DRK, skip="xXyY")  # closed end: dark
    for s in (-1, 1):  # gate of two leaves, shut, inside
        x0, x1 = span(s * .02, s * 1.8)
        for y0, y1 in ((.08, .24), (1.50, 1.62), (2.96, 3.08)):
            p.box(x0, x1, y0, y1, .44, .54, MET)
        for y0, y1 in ((.24, 1.50), (1.62, 2.96)):
            p.box(x0, x1, y0, y1, .48, .50, STL, skip="yY")
            for k in range(4):
                x = x0 + .02 + k * (1.78 - .12) / 3
                p.box(x, x + .08, y0, y1, .45, .48, MET, skip="yYZ")
        p.box(s * .40 - .035, s * .40 + .035, .05, .12, -b, .62, STL, skip="yZ")  # rails of the carts
    p.box(-.16, .16, 1.46, 1.66, .39, .44, RED, skip="Z")
    for k in range(5):
        z = -b + .08 + k * .36
        p.box(-.65, .65, 0, .05, z, z + .18, WOD, skip="y", grain=0, off=(k * .3, k * .2))


@piece("SM_Base_Mine_Frame", 1200, (None, 7.0, None))
def mine_frame(p):
    top, yw, r = 5.75, 6.0, 1.0
    legs = [(sx, sz) for sx, sz in ((-1, -1), (1, -1), (-1, 1), (1, 1))]

    def at(i, y):
        k = y / top
        return legs[i][0] * (1.35 - .90 * k), y, legs[i][1] * (1.5 - .88 * k)
    for i in range(4):
        a = at(i, .1)
        p.bar(a, at(i, top), .30, MET)
        p.box(a[0] - .30, a[0] + .30, 0, .18, a[2] - .30, a[2] + .30, CON, bevel=.03, flat="y")
    for i, j in ((0, 1), (2, 3), (0, 2), (1, 3)):
        ys = (.2, 2.0, 3.7, 5.3)
        for y0, y1 in zip(ys, ys[1:]):
            p.bar(at(i, y1), at(j, y1), .14, MET)
            p.bar(at(i, y0), at(j, y1), .08, STL)
            p.bar(at(j, y0), at(i, y1), .08, STL)
    for s in (-1, 1):
        p.box(*span(s * .58, s * .32), top - .05, top + .15, -.80, .80, MET, bevel=.015)
        p.box(*span(s * .52, s * .36), top + .15, yw + .14, -.16, .16, MET, skip="y")
    p.cyl((-.56, yw, 0), (.56, yw, 0), .09, STL, 10)
    n = 20  # big wheel in the plane YZ: seen whole from the sides (+X, -X)

    def rim(k, q, x):
        return x, yw + q * math.sin(2 * math.pi * k / n), q * math.cos(2 * math.pi * k / n)
    for k in range(n):
        for q0, x0, q1, x1 in ((r, -.09, r, .09), (r, .09, .84, .09), (.84, .09, .84, -.09), (.84, -.09, r, -.09)):
            p.face([rim(k, q0, x0), rim(k + 1, q0, x0), rim(k + 1, q1, x1), rim(k, q1, x1)], STL, rim(k + .5, .92, 0))
    for k in range(0, n, 4):
        p.bar(rim(k, .10, 0), rim(k, .86, 0), .08, STL)
    p.cyl((-.14, yw, 0), (.14, yw, 0), .17, DRK, 10)
    p.bar((0, 0, -.97), (0, yw, -.97), .035, DRK)  # rope down to the shaft, and back to the winch
    p.bar((0, yw + .66, .74), (0, .35, 2.2), .035, DRK)
    p.box(-.35, .35, 0, .55, 1.95, 2.55, MET, bevel=.03, flat="y")


def pile(p, w, d, h, seed, lumps):
    rnd = random.Random(seed)
    n, rings = 14, []

    def lim(v, m):
        return max(-m, min(m, v))
    for y, k in ((0, 1.02), (.34, .99), (.68, .88), (.92, .68), (1.0, .38)):
        rough = [rnd.uniform(.84, 1.0) for _ in range(n)]

        def out(i):  # a squarish outline: sides nearly straight for someone crouched against it
            t = 2 * math.pi * i / n
            return rough[i] / max(abs(math.cos(t)), abs(math.sin(t))) ** .55
        rings.append([(lim(x, w / 2), yy if y in (0, 1) else yy + rnd.uniform(-.09, .09), lim(z, d / 2))
                      for x, yy, z in ring(0, y * h, 0, w / 2 * k, d / 2 * k, n, f=out)])
    p.loft(rings, ORE, caps=(False, True))
    for _ in range(lumps):  # loose stones and pure ore lumps stuck in the sides
        a, y, s = rnd.uniform(0, 6.28), rnd.uniform(.10, .92), rnd.uniform(.10, .18)
        k = (.93 - .12 * y if y < .68 else .85 - .83 * (y - .68)) * .95 / max(abs(math.cos(a)), abs(math.sin(a))) ** .55
        cx, cy, cz = lim(w / 2 * k * math.cos(a), w / 2 - s), y * h * .95, lim(d / 2 * k * math.sin(a), d / 2 - s)
        p.loft([ring(cx, cy - s * .6, cz, s * .55, s * .55, 5), ring(cx, cy, cz, s, s, 5, .3),
                ring(cx, min(cy + s * .8, h - .005), cz, s * .5, s * .5, 5, .5)], TEAL if rnd.random() < .62 else ORE, caps=(False, True))


piece("SM_Base_Ore_Pile_A", 500, (2.40, 1.10, None))(lambda p: pile(p, 2.40, 1.70, 1.10, 5, 15))
piece("SM_Base_Ore_Pile_B", 500, (1.60, 1.10, None))(lambda p: pile(p, 1.60, 1.40, 1.10, 8, 12))


@piece("SM_Base_Cart", 500, (1.60, 1.10, 1.0))
def cart(p):
    def q(x, y, z):
        return [(-x, y, -z), (x, y, -z), (x, y, z), (-x, y, z)]
    p.box(-.78, .78, .14, .30, -.36, .36, DRK, bevel=.02)
    p.loft([q(.60, .30, .36), q(.76, .92, .48)], MET, caps=(True, False))
    a, b, c = q(.80, .92, .50), q(.80, .98, .50), q(.72, .98, .42)
    p.loft([a, b], STL, caps=(True, False))
    for i in range(4):
        p.face([b[i], b[(i + 1) % 4], c[(i + 1) % 4], c[i]], STL, (0, 0, 0))
    for s in (-1, 1):
        for x in (-.46, .46):
            p.cyl((x, .16, s * .37), (x, .16, s * .44), .16, STL, 12)
            p.cyl((x, .16, s * .44), (x, .16, s * .465), .05, DRK, 8, caps="1")
        for x in (-.35, .35):
            p.bar((x * .95, .31, s * .375), (x * 1.08, .91, s * .495), .05, STL)
    rnd = random.Random(3)  # load of ore up to 1.10
    nx, nz, g = 5, 3, {}
    for i in range(nx + 1):
        for j in range(nz + 1):
            rim = i in (0, nx) or j in (0, nz)
            g[i, j] = (-.72 + 1.44 * i / nx, .96 if rim else rnd.uniform(1.0, 1.06), -.42 + .84 * j / nz)
    for i in range(nx):
        for j in range(nz):
            p.face([g[i, j], g[i + 1, j], g[i + 1, j + 1]], ORE, (0, 0, 0))
            p.face([g[i, j], g[i + 1, j + 1], g[i, j + 1]], ORE, (0, 0, 0))
    for x, z, s in ((-.35, .05, .11), (.10, -.15, .10), (.38, .12, .12), (-.05, .18, .08)):
        p.loft([ring(x, .98, z, s * .9, s * .9, 5), ring(x, 1.04, z, s, s, 5, .3), ring(x, 1.10, z, s * .45, s * .45, 5, .5)], TEAL,
               caps=(False, True))


@piece("SM_Base_Crate_Explosive", 150, (.60, .60, .60))
def crate_explosive(p):
    p.box(-.28, .28, .02, .58, -.28, .28, WOD, grain=0)
    for y0, y1 in ((0, .10), (.50, .60)):
        p.box(-.30, .30, y0, y1, -.30, .30, WOD, bevel=.008, grain=0, off=(.2, y0 + .3))
    for ry in (0, 90, 180, 270):  # plain warning stripes on the four sides
        with p.at(ry=ry):
            z, w = .284, .287
            p.face([(-.28, .20, z), (.28, .20, z), (.28, .40, z), (-.28, .40, z)], DRK, (0, .3, 0))
            for k in range(3):
                x = -.27 + k * .185
                p.face([(x, .20, w), (x + .085, .20, w), (x + .17, .40, w), (x + .085, .40, w)], YEL, (0, .3, 0))


# ---------------------------------------------------------------- Depot
LEVELS = (.10, .80, 1.50, 2.12)


@piece("SM_Base_Shelf", 300, (3.0, 2.20, 1.0))
def shelf(p):
    for x in (-1.47, 0, 1.47):
        for s in (-1, 1):
            p.box(x - .03, x + .03, 0, 2.20, *span(s * .50, s * .44), MET, skip="y")
    for x in (-1.47, 1.47):
        p.bar((x, .15, -.45), (x, .80, .45), .03, STL)
        p.bar((x, 1.50, .45), (x, 2.1, -.45), .03, STL)
    for y in LEVELS:
        p.box(-1.44, 1.44, y, y + .05, -.47, .47, STL)
        if y > .5:
            for s in (-1, 1):
                p.box(-1.44, 1.44, y - .03, y + .06, *span(s * .465, s * .49), YEL if y < 2 and s < 0 else MET, skip="xX")


def crate(p, x0, x1, y0, y1, z0, z1, mt=None):
    p.box(x0, x1, y0, y1, z0, z1, mt or WOD, bevel=0 if mt == BOX else .012, flat="y", skip="y", grain=0, off=(x0 * 1.7, y0 * 1.3))


def sack(p, x0, x1, y0, y1, z0, z1):
    cx, cz, h = (x0 + x1) / 2, (z0 + z1) / 2, y1 - y0

    def r(y, k):
        return [(cx + (x1 - x0) / 2 * k * u, y, cz + (z1 - z0) / 2 * k * v) for u, v in
                ((1, .6), (.6, 1), (-.6, 1), (-1, .6), (-1, -.6), (-.6, -1), (.6, -1), (1, -.6))]
    p.loft([r(y0, .84), r(y0 + h * .4, 1), r(y1, .78)], SAK, smooth=True, caps=(False, True))


@piece("SM_Base_Shelf_Load_Food", 500)
def load_food(p):
    """Same pivot as the shelf. Open crates with green on top, cartons and sacks; fills the three bays."""
    y = [v + .05 for v in LEVELS]
    for x0, w in ((-1.40, .92), (.06, .92)):
        sack(p, x0, x0 + w, y[0], y[0] + .27, -.43, .43)
        sack(p, x0 + .02, x0 + w - .03, y[0] + .25, y[0] + .52, -.42, .42)
    crate(p, -.44, -.04, y[0], y[0] + .56, -.43, .43)
    crate(p, 1.02, 1.42, y[0], y[0] + .50, -.43, .43, BOX)
    for x0, w, h, m in ((-1.42, .62, .48, WOD), (-.78, .72, .58, BOX), (.06, .66, .48, WOD), (.74, .68, .50, BOX)):
        crate(p, x0, x0 + w, y[1], y[1] + h, -.43, .43, m)
        if m == WOD:
            p.box(x0 + .05, x0 + w - .05, y[1] + h, y[1] + h + .06, -.38, .38, LEF, skip="y")
    for x0, w, h, m in ((-1.42, .70, .50, BOX), (-.70, .64, .44, BOX), (.06, .44, .50, SAK), (.52, .44, .46, SAK), (.98, .44, .50, WOD)):
        if m == SAK:
            sack(p, x0, x0 + w, y[2], y[2] + h, -.43, .43)
        else:
            crate(p, x0, x0 + w, y[2], y[2] + h, -.43, .43, m)


@piece("SM_Base_Shelf_Load_Material", 500)
def load_material(p):
    """Same pivot as the shelf. Steel bars, boxes of ore and drums; fills the three bays."""
    y = [v + .05 for v in LEVELS]
    for x0 in (-1.42, .06):
        for k in range(3):
            p.box(x0 + k * .03, x0 + 1.34 - k * .03, y[0] + k * .17, y[0] + .16 + k * .17, -.42 + k * .02, .42 - k * .02, STL,
                  skip="y", off=(k * .3, 0))
    for x0, w in ((-1.42, .67), (-.72, .67), (.06, .67), (.76, .66)):
        p.box(x0, x0 + w, y[1], y[1] + .42, -.43, .43, MET, skip="y", off=(x0, 0))
        c, h = x0 + w / 2, y[1] + .42
        p.loft([ring(c, h + .001, 0, w / 2 - .02, .41, 8, .5), ring(c, h + .13, 0, w / 4, .22, 8, .5)], ORE, caps=(False, True))
        if x0 != .06:
            p.loft([ring(c - .05, h + .06, -.15, .10, .10, 5), ring(c - .05, h + .17, -.15, .05, .05, 5, .5)], TEAL, caps=(False, True))
    for x in (-1.17, -.73, -.29, .31, .75, 1.19):
        for z in (-.21, .21):
            p.cyl((x, y[2], z), (x, y[2] + .50, z), .205, MET if x < 0 else STL, 8, caps="1")


@piece("SM_Base_Pallet_Crates", 400, (1.20, 1.10, 1.20))
def pallet(p):
    for z in (-.55, 0, .55):
        p.box(-.60, .60, 0, .10, z - .05, z + .05, WOD, skip="y", grain=0, off=(z, z))
    p.box(-.60, .60, .10, .14, -.60, .60, WOD, grain=2)
    crate(p, -.58, .10, .14, .68, -.58, .58)
    crate(p, .12, .58, .14, .68, -.58, .02, BOX)
    crate(p, .12, .58, .14, .68, .04, .58)
    crate(p, -.57, 0, .68, 1.09, -.57, -.01, BOX)
    crate(p, -.57, 0, .68, 1.09, .01, .57)
    crate(p, .02, .57, .68, 1.09, -.57, .57)
    for x in (-.30, .34):  # straps
        for s in (-1, 1):
            p.box(x - .03, x + .03, .14, 1.092, *span(s * .57, s * .59), DRK, skip="yY")
        p.box(x - .03, x + .03, 1.092, 1.10, -.59, .59, DRK, skip="y")


# ---------------------------------------------------------------- All buildings
@piece("SM_Base_Study", 150)
def study(p):
    p.box(-.25, .25, 0, .012, -.18, .18, FOL)
    p.box(-.235, .24, .012, .048, -.17, .17, WHT, skip="yYx")
    p.box(-.25, .25, .048, .06, -.18, .18, FOL)
    p.box(-.262, -.25, 0, .06, -.18, .18, FOL, skip="X")
    p.box(-.17, .17, .06, .08, -.14, .10, DRK, skip="y")  # computer
    p.box(-.145, .145, .08, .083, -.02, .075, STL, skip="y")
    p.box(-.05, .05, .08, .083, -.115, -.05, STL, skip="y")
    with p.at((0, .08, .10), rx=14):
        p.box(-.17, .17, 0, .225, -.005, .008, DRK)
        p.box(-.155, .155, .015, .21, -.008, -.005, SCR, skip="Z")
        for x, y, m in ((.02, .15, YEL), (.09, .11, WHT), (.06, .07, WHT)):
            p.box(-.12, x, y, y + .018, -.011, -.008, m, skip="Z")


def ceiling_light(p, broken):
    """Pivot on top, at the ceiling: everything hangs below y = 0."""
    p.box(-.60, .60, -.02, 0, -.13, .13, MET)
    for s in (-1, 1):
        p.extrude([(-.02, s * .13), (-.02, s * .06), (-.07, s * .11), (-.07, s * .13)], 0, -.60, .60, MET)
        p.box(*span(s * .595, s * .56), -.10, -.02, -.055, .055, DRK, skip="Y")
    if not broken:
        p.cyl((-.56, -.075, 0), (.56, -.075, 0), .035, LGT, 10, caps="")
        return
    for x, end, d in ((-.40, -.56, .05), (.48, .56, -.05)):
        p.cyl((end, -.075, 0), (x, -.075, 0), .035, DRK, 10, caps="")
        for k in range(5):
            a, b = 2 * math.pi * k / 5, 2 * math.pi * (k + 1) / 5
            pts = [(q, -.075 + .035 * math.sin(t), .035 * math.cos(t)) for t, q in ((a, x), (b, x), ((a + b) / 2, x + d * (1 + .5 * (k % 2))))]
            p.face(pts, GLS, (x, -.075, 0))


piece("SM_Base_CeilingLight", 200, (1.20, None, None))(lambda p: ceiling_light(p, False))
piece("SM_Base_CeilingLight_Broken", 200, (1.20, None, None))(lambda p: ceiling_light(p, True))

if __name__ == "__main__":
    run(OUT)
