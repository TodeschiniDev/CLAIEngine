"""REQ-09: hazard signs and the electrical pieces around the generator. Front -Z (its viewer's right is -X).
Signs: pivot in the middle of the back (z = 0), plate to -Z. Others: pivot mid-base.
blender -b --factory-startup --python tools/models/req09_hazard.py -- [out] [name filter]"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base_mats import CON, DRK, MET, STL
from prop_kit import mat, piece, run
from shapes import span

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "inbox", "REQ-09")
SGN = mat("M_Signs", "T_Base_Signs", tile=1)
RUB = mat("M_Rubber", color=(.16, .16, .15))
POR = mat("M_Porcelain", color=(.56, .38, .26))
CELLS = {"Shock": (0, 0), "Danger": (1, 0), "Flammable": (2, 0), "NoEntry": (3, 0),
         "Back": (0, 1), "Yellow": (1, 1), "Black": (2, 1), "Lens": (3, 1)}


def cell(name, a=.5, b=.5):
    """uv of a point (a, b) in 0..1 inside a cell of the atlas; a to the right, b up."""
    cx, cy = CELLS[name]
    return (cx + .02 + .96 * a) / 4, 1 - (cy + .98 - .96 * b) / 4


def plain(name):
    return lambda q, n: cell(name)


def sign_uv(name, w=.5):
    def uv(q, n):
        if n.z < -.5:  # the face; seen from -Z its right is -X
            return cell(name, (w / 2 - q[0]) / w, (q[1] + w / 2) / w)
        return cell("Back")
    return uv


def stripes(q, n):
    """Yellow and black at 45 degrees, 512 px per metre, along x."""
    v = q[1] if abs(n.y) < .5 else q[2]
    return q[0] / 2 + (q[2] if abs(n.x) > .5 else 0) / 2, .25 + (v % .9) / 2 * .5


def plate(p, name, c=(0, 0, 0)):
    """0.50 x 0.50 x 0.02 sign whose back is at z = c[2], centred on c."""
    with p.at(c):
        p.box(-.25, .25, -.25, .25, -.02, 0, SGN, uv=sign_uv(name))


for nm in ("Shock", "Danger", "Flammable", "NoEntry"):
    piece(f"SM_Base_Sign_{nm}", 40, (.50, .50, .02), .05)(lambda p, nm=nm: plate(p, nm))


@piece("SM_Base_Sign_Post", 150, (None, 1.80, None))
def sign_post(p):
    p.box(-.12, .12, 0, .015, -.12, .12, STL, skip="y")
    p.box(-.03, .03, .015, 1.79, .01, .07, MET, skip="y")
    p.box(-.035, .035, 1.79, 1.80, .005, .075, STL, skip="y")
    plate(p, "Shock", (0, 1.50, .01))
    plate(p, "NoEntry", (0, .96, .01))
    for y in (1.36, 1.64, .82, 1.10):  # clamps
        p.box(-.05, .05, y, y + .03, .07, .085, STL, skip="z")


@piece("SM_Base_Transformer", 700, (1.60, None, 1.20))
def transformer(p):
    p.box(-.80, .80, 0, .12, -.60, .60, CON, bevel=.02, flat="y")
    p.box(-.50, .50, .12, 1.22, -.45, .45, MET, bevel=.02, flat="y", skip="y")
    p.box(-.54, .54, 1.22, 1.28, -.49, .49, MET, bevel=.015)
    for s in (-1, 1):  # cooling fins on the two sides
        x0, x1 = span(s * .50, s * .78)
        for k in range(6):
            z = -.38 + k * .15
            p.box(x0, x1, .22, 1.07, z - .012, z + .012, MET, skip="x" if s > 0 else "X")
        for y in (.20, 1.10):
            p.box(*span(s * .50, s * .80), y - .03, y, -.40, .40, MET, skip="x" if s > 0 else "X")
    for k in range(3):  # three insulators on top, thin
        x = -.30 + k * .30
        p.cyl((x, 1.28, -.10), (x, 1.34, -.10), .07, STL, 6, caps="1")
        for j in range(3):
            y = 1.34 + j * .09
            p.cyl((x, y, -.10), (x, y + .03, -.10), .085, POR, 6, r1=.05, caps="0")
            p.cyl((x, y + .03, -.10), (x, y + .09, -.10), .035, POR, 6, caps="")
        p.cyl((x, 1.61, -.10), (x, 1.66, -.10), .03, STL, 6, caps="1")
    p.box(.20, .40, 1.28, 1.48, .16, .36, MET, bevel=.015, flat="y", skip="y")  # oil box
    plate(p, "Shock", (0, .72, -.45))
    p.box(-.38, -.30, .20, .40, -.47, -.45, STL, skip="Z")  # drain valve


@piece("SM_Base_Electric_Cabinet", 250, (1.20, 2.00, .60))
def cabinet(p):
    p.box(-.60, .60, 0, .10, -.28, .28, DRK, skip="y")
    p.box(-.60, .60, .10, 1.96, -.28, .28, MET)
    p.box(-.62, .62, 1.96, 2.00, -.30, .30, MET)
    for s in (-1, 1):
        x0, x1 = span(s * .01, s * .58)
        p.box(x0, x1, .14, 1.92, -.29, -.28, MET, skip="Z", off=(s * .5, .3))
        c = (x0 + x1) / 2
        for y in (.30, 1.62):  # air grilles: dark slot, louvres over it
            p.box(c - .16, c + .16, y, y + .18, -.296, -.29, DRK, skip="Z")
            for k in range(2):
                p.box(c - .16, c + .16, y + .03 + k * .08, y + .065 + k * .08, -.308, -.296, MET, skip="Z")
        p.box(s * .04 - .015, s * .04 + .015, .95, 1.15, -.305, -.29, STL, skip="Z")
    plate(p, "Shock", (.33, 1.20, -.29))


R, ZC = .045, .08  # cable radius and distance from the middle


def cable_ring(x, z):
    return [(x, R + R * math.sin(t), z + R * math.cos(t)) for t in [2 * math.pi * (i + .5) / 6 for i in range(6)]]


def clamp(p, x):
    p.box(x - .03, x + .03, .085, .10, -.15, .15, STL, skip="y")
    for z in (-.15, 0, .15):
        p.box(x - .03, x + .03, 0, .085, z - .012, z + .012, STL, skip="y")


@piece("SM_Base_Cable_Run", 120, (2.0, .10, None))
def cable_run(p):
    """Runs from x = -1 to +1; the next one starts where this ends. Clamps every metre, also across pieces."""
    for z in (-ZC, ZC):
        p.loft([cable_ring(-1, z), cable_ring(1, z)], RUB, caps=(False, False), smooth=True)
    for x in (-.5, .5):
        clamp(p, x)


@piece("SM_Base_Cable_Corner", 160, None)
def cable_corner(p):
    """Turns from the +X way to the -Z way: comes in at x = -0.5 (z = 0) along +X, goes out at z = -0.5 (x = 0) along -Z.
    The pivot is where the axes of the two runs cross. A Cable_Run fits with its pivot at (-1.5, 0, 0), the other at (0, 0, -1.5) turned 90."""
    c = (-.5, -.5)
    for z in (-ZC, ZC):
        r = .5 + z
        rings = []
        for k in range(6):
            a = math.pi / 2 * k / 5  # 0: at the start, pointing +X
            d = (math.sin(a), math.cos(a))  # from the centre to the axis point
            rings.append([(c[0] + (r + dz) * d[0], y, c[1] + (r + dz) * d[1]) for _, y, dz in
                          [(0, R + R * math.sin(t), R * math.cos(t)) for t in [2 * math.pi * (i + .5) / 6 for i in range(6)]]])
        p.loft(rings, RUB, caps=(False, False), smooth=True)
    a = math.pi / 4
    with p.at((c[0] + .5 * math.sin(a), 0, c[1] + .5 * math.cos(a)), ry=-45):
        clamp(p, 0)


@piece("SM_Base_Barrier_Hazard", 150, (2.0, 1.0, .40))
def barrier_hazard(p):
    for x in (-.92, .92):  # A legs
        for s in (-1, 1):
            p.bar((x, .95, 0), (x, 0, s * .175), .05, MET, caps="0")
        p.bar((x, .30, -.14), (x, .30, .14), .035, MET)
    for y0, y1 in ((.74, 1.0), (.36, .56)):
        p.box(-1.0, 1.0, y0, y1, -.025, .025, SGN, uv=stripes)


@piece("SM_Base_Beacon", 120, (.20, .25, .20))
def beacon(p):
    """Bottom on the wall or machine top; the lamp centre is 0.15 m above the pivot."""
    p.cyl((0, 0, 0), (0, .06, 0), .10, DRK, 10, r1=.09, caps="1")
    p.cyl((0, .06, 0), (0, .21, 0), .075, SGN, 10, r1=.07, caps="", uv=plain("Lens"))
    p.cyl((0, .21, 0), (0, .25, 0), .07, SGN, 10, r1=.035, caps="1", uv=plain("Lens"))
    for k in range(3):
        a = 2 * math.pi * k / 3
        p.bar((.083 * math.cos(a), .06, .083 * math.sin(a)), (.08 * math.cos(a), .225, .08 * math.sin(a)), .014, DRK, caps="1")


if __name__ == "__main__":
    run(OUT)
