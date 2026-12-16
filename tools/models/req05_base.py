"""REQ-05: walls, fences, gates, guard post, tower, lamps and barriers of the base.
blender -b --factory-startup --python tools/models/req05_base.py -- [out] [name filter]"""
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base_mats import *  # noqa: F403
from prop_kit import piece, run

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "inbox", "REQ-05")
DEEP = -0.6  # walls and fences go into the ground


def half_profile(steps):
    """(half thickness, height) going up -> closed profile in (y, z) for extrude along x."""
    return [(y, z) for z, y in steps] + [(y, -z) for z, y in reversed(steps)]


@piece("SM_Base_Wall_2m", 200, (2.0, 3.45, 0.30), 0.02)
def wall(p):
    c = 0.015
    p.extrude(half_profile([(.15, DEEP), (.15, .40), (.115, .45), (.115, 1.50), (.095, 1.52), (.095, 1.54), (.115, 1.56),
                            (.115, 2.60), (.15, 2.65), (.15, 2.85 - c), (.15 - c, 2.85)]), 0, .12, 1.88, CON, caps=False)
    p.box(0, .12, DEEP, 2.85, -.15, .15, CON, bevel=c, flat="yX")
    p.box(1.88, 2, DEEP, 2.85, -.15, .15, CON, bevel=c, flat="yx")


@piece("SM_Base_Wall_Post", 100, (0.40, 3.60, 0.40), 0.02)
def wall_post(p):
    p.box(-.19, .19, DEEP, 2.86, -.19, .19, CON, bevel=.025, flat="yY", skip="yY")
    p.box(-.20, .20, 2.86, 3.0, -.20, .20, CON, bevel=.03, flat="y")


def wood_post(p):
    p.box(-.10, .10, DEEP, 1.20, -.10, .10, WOD, bevel=.015, flat="y", grain=1)


@piece("SM_Base_FenceWood_2m", 150, (2.10, 1.80, None))
def fence_wood(p):
    wood_post(p)
    for i, y in enumerate((-.42, -.14, .12, .38, .64, .90)):
        dy = (0, .012, -.008, .006, -.01, .004)[i]
        p.box(0, 2, y + dy, y + dy + .17, .10, .14, WOD, grain=0, off=(i * .37, i * .19))


piece("SM_Base_FenceWood_Post", 100, (0.20, 1.80, 0.20))(wood_post)


def wire_post(p):
    p.cyl((0, DEEP, 0), (0, 1.97, 0), .10, STL, 10, caps="")
    p.cyl((0, 1.97, 0), (0, 2.0, 0), .10, STL, 10, r1=.07, caps="1")


@piece("SM_Base_FenceWire_2m", 400, (2.10, 2.60, 0.20))
def fence_wire(p):
    wire_post(p)
    w = .025
    for y in (.06, 1.92):
        p.bar((0, y, 0), (2, y, 0), .06, STL)
    for k in range(8):
        y = -.49 + .28 * k + (0 if k < 2 else .05)
        if not .02 < y < .10:
            p.bar((0, y, -w / 2), (2, y, -w / 2), w, STL)
    for k in range(1, 7):
        x = 2 * k / 7
        p.bar((x, DEEP, w / 2), (x, 1.90, w / 2), w, STL)


piece("SM_Base_FenceWire_Post", 100, (0.20, 2.60, 0.20))(wire_post)


def corrugated(p, x0, x1, y0, y1, ribs, z=.02, d=.035, mt=None):
    """Trapezoid sheet metal, closed, ribs along y."""
    s = (x1 - x0) / ribs
    up, dn = [], []
    for i in range(ribs):
        a = x0 + i * s
        for f, h in ((0, 0), (.45, 0), (.55, 1), (.9, 1)):
            up.append((a + f * s, z + h * d))
            dn.append((a + f * s, -z + h * d))
    up.append((x1, z)), dn.append((x1, -z))
    p.extrude(dn + up[::-1], 1, y0, y1, mt or MET, caps=False)


@piece("SM_Base_Gate_Leaf", 500, (4.30, 2.60, 0.12), 0.02)
def gate_leaf(p):
    b, t = .012, .06
    p.box(0, .12, .05, 2.60, -t, t, MET, bevel=b, flat="X")
    p.box(4.18, 4.30, .05, 2.60, -t, t, MET, bevel=b, flat="x")
    for y0, y1 in ((.05, .23), (1.25, 1.35), (2.48, 2.60)):
        p.box(.12, 4.18, y0, y1, -t, t, MET, skip="xX")
    corrugated(p, .12, 4.18, .23, 1.25, 9, .012, .03)
    corrugated(p, .12, 4.18, 1.35, 2.48, 9, .012, .03)
    for x in (1.45, 2.77):  # inner stiles and the pull handle, on the base side
        for y0, y1 in ((.23, 1.25), (1.35, 2.48)):
            p.box(x, x + .08, y0, y1, -t, -.02, MET, skip="yYZ")
    for x in (.45, 3.85):
        p.cyl((x, .07, -.03), (x, .07, .03), .07, STL, 10)


@piece("SM_Base_Gate_Rail", 60, (8.60, 0.03, None), 0.02)
def gate_rail(p):
    p.box(0, 8.6, 0, .012, -.14, .14, CON, skip="y")
    p.box(0, 8.6, .012, .03, -.02, .02, STL, skip="y")


@piece("SM_Base_Gate_Post", 250, (0.50, 3.80, 0.50), 0.02)
def gate_post(p):
    p.box(-.235, .235, DEEP, 2.80, -.235, .235, CON, bevel=.03, flat="yY", skip="yY")
    p.box(-.25, .25, 2.80, 2.93, -.25, .25, CON, bevel=.03, flat="y")
    for sx in (-1, 1):  # steel corner guards
        for sz in (-1, 1):
            x0, x1 = sorted((sx * .25, sx * .16))
            z0, z1 = sorted((sz * .25, sz * .16))
            p.box(x0, x1, 0, 1.1, z0, z1, MET, bevel=.02, flat="yx"[0:1] + ("x" if sx > 0 else "X") + ("z" if sz > 0 else "Z"),
                  skip=("x" if sx > 0 else "X") + ("z" if sz > 0 else "Z"))
    p.cyl((0, 2.93, 0), (0, 2.98, 0), .11, DRK, 10, caps="1")
    p.cyl((0, 2.98, 0), (0, 3.14, 0), .085, AMB, 10, r1=.08, caps="")
    p.cyl((0, 3.14, 0), (0, 3.20, 0), .095, DRK, 10, r1=.05)


@piece("SM_Base_Gate_Small_Leaf", 250, (1.20, 2.30, 0.08), 0.02)
def small_leaf(p):
    t = .03
    p.box(0, .10, 0, 2.30, -t, t, MET, bevel=.008, flat="yX")
    p.box(1.10, 1.20, 0, 2.30, -t, t, MET, bevel=.008, flat="yx")
    for y0, y1 in ((0, .18), (1.00, 1.12), (2.20, 2.30)):
        p.box(.10, 1.10, y0, y1, -t, t, MET, skip="xX")
    for y0, y1 in ((.18, 1.00), (1.12, 2.20)):
        p.box(.10, 1.10, y0, y1, -.014, .014, MET, skip="xXyY")
    for s in (-1, 1):
        p.box(1.115, 1.185, .98, 1.16, *sorted((s * t, s * .034)), DRK, skip="z" if s > 0 else "Z")
        p.box(1.00, 1.17, 1.06, 1.085, *sorted((s * .034, s * .046)), STL)
    for y in (.25, 1.95):
        p.cyl((.015, y, t), (.015, y + .14, t), .014, STL, 8)


@piece("SM_Base_Gate_Panel", 200, (None, 1.20, None), 0.02)
def gate_panel(p):
    p.box(-.17, .17, 0, .03, -.17, .17, STL, bevel=.01, flat="y")
    p.box(-.10, .10, .03, .80, -.10, .10, MET, bevel=.015, flat="yY", skip="yY")
    # head: side profile (z, y), front leaning back
    c = .18
    prof = [(.80, -.13), (.80, .12), (1.20, .12), (1.20, -.02), (.90, -.13)]
    p.extrude(prof, 0, -c, c, MET)
    lean = math.degrees(math.atan2(.11, .30))
    with p.at((0, 1.05, -.075), rx=lean):
        p.box(-.14, .14, -.125, .125, -.008, .002, DRK, skip="Z")
        p.cyl((0, -.02, -.008), (0, -.02, -.02), .085, YEL, 12, caps="1")
        p.cyl((0, -.02, -.02), (0, -.02, -.05), .06, RED, 12, r1=.055, caps="1")
        for x in (-.09, .09):
            p.cyl((x, .095, -.008), (x, .095, -.02), .014, AMB if x < 0 else STL, 8, caps="1")


@piece("SM_Base_GuardPost", 800, (2.10, 2.60, 2.10))
def guard_post(p):
    h, t, i = 2.36, .20, .80
    p.box(-1.0, 1.0, 0, .03, -1.0, 1.0, CON, skip="y")
    win = (-.60, .60, 1.10, 2.05)
    # walls: local x along the wall, outside +z
    for ry, hole, half in ((0, win, 1.0), (180, (-.50, .50, .03, 2.13), 1.0), (90, win, i), (-90, win, i)):
        with p.at(ry=ry):
            lo = max(hole[2], .03)
            p.wall(-half, half, .03, h, i, i + t, MET, INN, MET, holes=[hole], trim=DRK if hole is win else STL, tw=.05)
            if hole is win:
                p.box(-.66, .66, 1.06, 1.099, i + t, i + t + .035, STL, skip="z")
    # concrete skirt, open at the door
    for ry in (0, 90, -90):
        with p.at(ry=ry):
            w = 1.02 if ry == 0 else 1.0
            p.box(-w, w, 0, .30, 1.0, 1.02, CON, skip="zyxX")
    for x0, x1 in ((-1.02, -.56), (.56, 1.02)):
        p.box(x0, x1, 0, .30, -1.02, -1.0, CON, skip="Zy" + ("x" if x0 < 0 else "X"))
    p.box(-.80, .80, 1.00, 1.05, .50, .80, WOD, skip="xXZ", grain=0)
    p.box(-.04, .04, .03, 1.00, .56, .78, WOD, skip="yY", grain=1)
    # roof: slab with a low slope to the back, light ceiling under it
    p.box(-.80, .80, h - .02, h, -.80, .80, INN, skip="xXzZY")
    prof = [(-1.05, h), (1.05, h), (1.05, 2.46), (-1.05, 2.60)]
    p.extrude([(y, z) for z, y in prof], 0, -1.05, 1.05, MET)


@piece("SM_Base_Tower", 1500, (None, 7.1, None))
def tower(p):
    f, e = 4.50, 1.60       # floor height, half platform
    L = 1.45                # leg centre
    for sx in (-1, 1):
        for sz in (-1, 1):
            p.box(sx * L - .25, sx * L + .25, 0, .25, sz * L - .25, sz * L + .25, CON, bevel=.03, flat="y")
            p.box(sx * L - .15, sx * L + .15, .25, f - .30, sz * L - .15, sz * L + .15, MET, bevel=.02, flat="yY", skip="yY")
            p.box(sx * (e - .10) - .10, sx * (e - .10) + .10, f + .90, f + 2.30, sz * (e - .10) - .10, sz * (e - .10) + .10, MET,
                  bevel=.015, flat="yY", skip="yY")
    # X bracing and belts; the ladder side has only the belts
    for ry in (0, 90, 180, 270):
        with p.at(ry=ry):
            p.box(-L + .15, L - .15, 2.12, 2.24, L - .06, L + .06, MET, skip="xX")
            for y0, y1 in ((.35, 2.10), (2.26, 4.15)):
                if ry != 180:
                    p.bar((-L + .12, y0, L + .03), (L - .12, y1, L + .03), .06, MET)
                    p.bar((-L + .12, y1, L - .04), (L - .12, y0, L - .04), .06, MET)
    # platform: steel edge, boards on top
    p.box(-e, e, f - .30, f - .06, -e, e, MET, bevel=.02, flat="Y")
    for k in range(8):
        w = 2 * e / 8
        p.box(-e + k * w + .008, -e + (k + 1) * w - .008, f - .06, f, -e, e, WOD, skip="y", grain=2, off=(k * .31, k * .37))
    # guard, 0.20 thick, open in the middle of -Z
    top, t, o = f + .90, .20, .40
    for ry, x0, x1 in ((0, -e, e), (180, -e, -o), (180, o, e), (90, -e + t, e - t), (-90, -e + t, e - t)):
        with p.at(ry=ry):
            p.box(x0, x1, f, top - .05, e - t + .015, e - .015, MET, skip="yY")
            p.box(x0, x1, top - .05, top, e - t, e, STL)
            p.box(x0, x1, f + .40, f + .46, e - .015, e, MET, skip="z")
    # roof: light ceiling, hip roof with a flat top for the searchlight
    r, y0, y1 = 1.75, f + 2.30, f + 2.60
    p.box(-r, r, y0, y0 + .10, -r, r, MET, skip="Y")
    q = .55
    p.loft([[(-r, y0 + .10, -r), (r, y0 + .10, -r), (r, y0 + .10, r), (-r, y0 + .10, r)],
            [(-q, y1, -q), (q, y1, -q), (q, y1, q), (-q, y1, q)]], STL, caps=(False, True))
    # ladder
    z = -e - .12
    for x in (-.26, .26):
        p.bar((x, 0, z), (x, f + 1.0, z), .06, STL, caps="1")
        for y in (.9, 2.6, 4.25):
            p.bar((x, y, z), (x, y, -L - .02 if y < 4 else -e), .04, STL)
    for k in range(15):
        p.bar((-.23, .30 + .30 * k, z), (.23, .30 + .30 * k, z), .035, STL)


AXIS = .83  # height of the searchlight's turning axis


@piece("SM_Base_Searchlight_Stand", 300, None)
def light_stand(p):
    p.cyl((0, 0, 0), (0, .05, 0), .30, MET, 14)
    p.cyl((0, .05, 0), (0, .34, 0), .10, MET, 10, caps="")
    p.box(-.44, .44, .34, .40, -.07, .07, MET, bevel=.012)
    for s in (-1, 1):
        p.box(*sorted((s * .44, s * .40)), .40, AXIS + .07, -.06, .06, MET, skip="y")
        p.cyl((s * .44, AXIS, 0), (s * .47, AXIS, 0), .045, STL, 8, caps="1")


def light_head(p, broken):
    R, n = .34, 16
    for a, b, z0, z1 in ((.20, R, -.24, -.06), (R, R, -.06, .24)):
        p.cyl((0, 0, z0), (0, 0, z1), a, MET, n, r1=b, caps="0" if a < R else "")
    p.cyl((0, 0, .24), (0, 0, .28), .37, DRK, n, caps="0")
    ring = lambda r, z: [(r * math.cos(2 * math.pi * i / n), r * math.sin(2 * math.pi * i / n), z) for i in range(n)]
    a, b = ring(.37, .28), ring(.32, .28)
    for i in range(n):
        j = (i + 1) % n
        p.face([a[i], a[j], b[j], b[i]], DRK, (0, 0, 0))
    for s in (-1, 1):
        p.cyl((s * .33, 0, 0), (s * .40, 0, 0), .05, STL, 8, caps="")
    if not broken:
        p.cyl((0, 0, .24), (0, 0, .26), .32, LGT, n, caps="1", smooth=False)
        return
    p.cyl((0, 0, .241), (0, 0, .28), .32, DRK, n, caps="")
    p.cyl((0, 0, .05), (0, 0, .241), .16, STL, 10, r1=.32, caps="0")
    p.cyl((0, 0, .05), (0, 0, .13), .05, DRK, 6, r1=.03, caps="1")
    rnd = random.Random(4)
    for i in range(n):  # shards left on the rim
        if i % 4 == 3:
            continue
        a0, a1 = 2 * math.pi * i / n, 2 * math.pi * (i + 1) / n
        k = .32 - rnd.uniform(.05, .13)
        m = a0 + (a1 - a0) * rnd.uniform(.2, .8)
        p.face([(.32 * math.cos(a0), .32 * math.sin(a0), .26), (.32 * math.cos(a1), .32 * math.sin(a1), .26),
                (k * math.cos(m), k * math.sin(m), .26)], GLS, (0, 0, 0))


piece("SM_Base_Searchlight_Head", 300, None)(lambda p: light_head(p, False))
piece("SM_Base_Searchlight_Head_Broken", 300, None)(lambda p: light_head(p, True))


def lamp(p, broken):
    p.box(-.19, .19, 0, .12, -.19, .19, CON, bevel=.02, flat="y")
    p.cyl((0, .12, 0), (0, .60, 0), .125, MET, 10, caps="1")
    p.cyl((0, .60, 0), (0, 4.40, 0), .10, MET, 10, r1=.075, caps="1")
    p.bar((0, 4.32, 0), (.62, 4.42, 0), .07, MET)
    p.bar((.05, 3.85, 0), (.45, 4.37, 0), .04, MET)
    prof = [(.55, 4.34), (1.05, 4.34), (1.05, 4.42), (.95, 4.50), (.62, 4.50), (.55, 4.44)]
    p.extrude(prof, 2, -.13, .13, MET)
    if not broken:
        p.box(.62, 1.0, 4.30, 4.34, -.09, .09, LGT, skip="Y")
        return
    p.box(.62, 1.0, 4.325, 4.34, -.09, .09, DRK, skip="Y")
    for x0, x1, s, d in ((.62, .74, -1, .045), (.80, .90, -1, .03), (.70, .84, 1, .04), (.90, 1.0, 1, .05)):
        p.face([(x0, 4.325, s * .09), (x1, 4.325, s * .09), ((x0 + x1) / 2 + .02, 4.325 - d, s * .085)], GLS, (.8, 4.3, 0))


piece("SM_Base_Lamp", 300, (None, 4.50, None))(lambda p: lamp(p, False))
piece("SM_Base_Lamp_Broken", 300, (None, 4.50, None))(lambda p: lamp(p, True))


@piece("SM_Base_Barrier_A", 100, (2.0, 0.90, 0.50))
def barrier(p):
    c = .025
    p.extrude(half_profile([(.25, 0), (.25, .30), (.235, .315), (.235, .60), (.25, .615), (.25, .90 - c), (.25 - c, .90)]),
              0, -.90, .90, CON, caps=False)
    p.box(-1, -.90, 0, .90, -.25, .25, CON, bevel=c, flat="yX")
    p.box(.90, 1, 0, .90, -.25, .25, CON, bevel=c, flat="yx")


@piece("SM_Base_Barrier_Sandbags", 800, (2.0, 0.90, 0.50))
def sandbags(p):
    rnd = random.Random(7)
    rows, h = 5, .195
    for r in range(rows):
        y = r * (.90 - h) / (rows - 1)
        edges = [-1, -.5, 0, .5, 1] if r % 2 == 0 else [-1, -.75, -.25, .25, .75, 1]
        for a, b in zip(edges, edges[1:]):
            j = lambda k: rnd.uniform(-k, k)
            x0, x1 = a - (.012 if a > -1 else 0), b + (.012 if b < 1 else 0)
            mid, dy = (x0 + x1) / 2 + j(.03), j(.004) if 0 < r < rows - 1 else 0
            rings = []
            for x, s in ((x0, .72), (mid, 1.0), (x1, .72)):
                zz, hh, cy = .25 * (.5 + s / 2) - abs(j(.004)), h / 2 * s, y + h / 2 + dy
                rings.append([(x, cy + v * hh, u * zz) for u, v in ((1, 0), (.82, 1), (-.82, 1), (-1, 0), (-.82, -1), (.82, -1))])
            p.loft(rings, CAN, smooth=True, off=(rnd.random(), rnd.random()))


if __name__ == "__main__":
    run(OUT)
