"""Trims of the block Command (command_look.py): window frames, sills, ribs, plinth, copings, beams, pipes, stair sides, light
strip, as in the reference pictures (inbox/conceito-comando/fonte/scene.py), around the blocks and panes of the map.

    blender -b --factory-startup --python tools/models/command_dress.py -- <placed.lua> <assets/base>

One model, only seen: its collision file is a crumb under the floor (a hand-written .col). Typed in the map's place (front +z,
ground y 0 = 20), turned at the end (front -z, as the buildings).
"""
import math
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from prop_kit import Piece, export, mat  # noqa: E402

TRIM = mat("M_Trim", "T_Base_Concrete", tile=2)
CONC = mat("M_Wall", "T_Base_Concrete_Wall", tile=(4, 6))
STEEL = mat("M_Steel", "T_Base_Steel", tile=1)
METAL = mat("M_Metal", "T_Base_Metal", tile=1)
OLIVE = mat("M_Olive", "T_Base_Olive", tile=1)
DARK = mat("M_Dark", color=(.06, .065, .07))
LIGHT = mat("Light_Strip", color=(1, .93, .8))

GROUND = [(-4, 4, 6, 11), (-15, -7, -6, 6), (-7, 7, -6, 6), (7, 15, -6, 1), (-7, 7, -11, -6)]  # x0 x1 z0 z1, the rooms by floor
UPPER = [(-15, -7, -6, 0), (-7, 7, -6, 6), (-7, 7, -11, -6)]
# Outer walls: from, to (x, z, outside on the left of the way), from, to height; doors (along, from the start: middle, half width)
WALLS = [
    ((4, 11), (-4, 11), .1, 4.5, [(4, 3.3)]), ((-4, 11), (-4, 6), .1, 4.5, []), ((4, 6), (4, 11), .1, 4.5, []),
    ((-7, 6), (-15, 6), .1, 4.2, []), ((-15, 6), (-15, -6), .1, 4.2, []), ((-15, -6), (-7, -6), .1, 4.2, []),
    ((-4, 6), (-7, 6), .1, 4.2, []), ((7, 6), (4, 6), .1, 4.2, []), ((7, 1), (7, 6), .1, 8.2, []),
    ((15, 1), (7, 1), .1, 4.2, [(1.65, .7)]), ((15, -6), (15, 1), .1, 4.2, []), ((7, -6), (15, -6), .1, 4.2, []),
    ((-7, -11), (7, -11), .1, 4.2, [(12.2, .7)]), ((-7, -6), (-7, -11), .1, 4.2, []), ((7, -11), (7, -6), .1, 4.2, []),
    ((7, 6), (-7, 6), 4.5, 8.2, [(7, 1.8)]), ((-7, 6), (-7, 0), 4.5, 8.2, []), ((7, -11), (7, 1), 4.5, 8.2, []),
    ((-7, 0), (-15, 0), 4.5, 8.2, []), ((-15, 0), (-15, -6), 4.5, 8.2, []), ((-15, -6), (-7, -6), 4.5, 8.2, []),
    ((-7, -11), (7, -11), 4.5, 8.2, []), ((-7, -6), (-7, -11), 4.5, 8.2, []),
]


def panes(path):
    for m in re.finditer(r'archetype = "block_glass\w*", x = (\S+), y = (\S+), z = (\S+), yaw = (\S+), box = \{ (\S+), (\S+), (\S+) \}', open(path, encoding="utf-8").read()):
        x, y, z, yaw, hw, hh, _ = (float(v) for v in m.groups())
        yield x, y - 20, z, yaw, hw, hh


def outside(x, z, dx, dz, rooms):
    return not any(a < x + dx < b and c < z + dz < d for a, b, c, d in rooms)


def window(p, x, y, z, yaw, hw, hh):
    tower = y > 8.6
    a = math.radians(yaw)
    nx, nz = math.sin(a), math.cos(a)  # the pane's +z
    if not tower and not outside(x, z, nx, nz, UPPER if y > 4.5 else GROUND):
        yaw += 180
    top = 2 * hh
    with p.at((x, y, z), ry=yaw):
        w = .035 if tower else .06
        for s in (-1, 1):
            p.box(min(s * hw, s * (hw - w)), max(s * hw, s * (hw - w)), 0, top, -.07, .07, STEEL)
        p.box(-hw + w, hw - w, 0, w, -.07, .07, STEEL), p.box(-hw + w, hw - w, top - w, top, -.07, .07, STEEL)
        n = max(1, round(2 * hw / (1.5 if tower else .95)))
        for i in range(1, n):
            at = -hw + 2 * hw * i / n
            p.box(at - .025, at + .025, w, top - w, -.05, .05, STEEL)
        if top > 1.8 and not tower:
            for i in range(n):
                q0, q1 = -hw + 2 * hw * i / n + (w if i == 0 else .025), -hw + 2 * hw * (i + 1) / n - (w if i == n - 1 else .025)
                p.box(q0, q1, top * .64 - .025, top * .64 + .025, -.05, .05, STEEL)
        if not tower:
            p.box(-hw - .1, hw + .1, -.1, .015, .08, .27, TRIM, .015)
            p.box(-hw - .1, hw + .1, top - .015, top + .12, .08, .29, TRIM, .015)


def wall(p, a, b, y0, y1, doors, glass):
    dx, dz = b[0] - a[0], b[1] - a[1]
    length = math.hypot(dx, dz)
    ux, uz = dx / length, dz / length
    holes = [(d - w - .05, d + w + .05) for d, w in doors]
    for x, y, z, _, hw, _ in glass:
        s, off = (x - a[0]) * ux + (z - a[1]) * uz, (x - a[0]) * -uz + (z - a[1]) * ux
        if abs(off) < .3 and y0 < y + .5 < y1 and -.1 < s < length + .1:
            holes.append((s - hw, s + hw))
    # local +x = from b to a (outside = +z): yaw with +x -> -u
    with p.at((b[0], 0, b[1]), ry=math.degrees(math.atan2(uz, -ux))):
        n = max(1, round(length / 2.6))
        for i in range(n + 1):
            s = length * i / n
            s = min(max(s, .0), length)
            if any(h0 - .18 < s < h1 + .18 for h0, h1 in holes):
                continue
            x = length - s
            p.box(x - .16, x + .16, y0 - (.1 if y0 < 1 else 0), y1, .1, .24, CONC, .02, skip="z")
        if y0 < 1:  # plinth, stopping at the doors
            at = -.15
            for h0, h1 in sorted((length - d - w, length - d + w) for d, w in doors) + [(length + .15, 0)]:
                p.box(at, h0, 0, .6, .1, .2, TRIM, .02, skip="z")
                at = h1


def coping(p, x0, x1, z0, z1, y, sides="xXzZ"):
    t, o = .32, .06
    for s in sides:
        q = {"x": (x0 - o, x0 + t, z0 - o, z1 + o), "X": (x1 - t, x1 + o, z0 - o, z1 + o),
             "z": (x0 + t, x1 - t, z0 - o, z0 + t), "Z": (x0 + t, x1 - t, z1 - t, z1 + o)}[s]
        p.box(q[0], q[1], y - .1, y + .05, q[2], q[3], STEEL, .015)


def stair_side(p):
    """The hall's open flight: x -3.9 (floor) to 2.31 (4.5 up), z -3.6..-1.9."""
    x0, x1, y0, y1 = -3.9, 2.31, .1, 4.5
    for z in (-3.63, -1.87):
        prof = [(x0 - .1, y0), (x0 + .25, y0), (x1, y1 - .33), (x1, y1 + .06), (x1 - .25, y1 + .06), (x0 - .1, y0 + .25)]
        for s in (-.025, .025):
            p.face([(a, b, z + s) for a, b in prof], OLIVE, (0, 2, z))
        for (a, b), (c, d) in zip(prof, prof[1:] + prof[:1]):
            p.face([(a, b, z - .025), (c, d, z - .025), (c, d, z + .025), (a, b, z + .025)], OLIVE, (-.8, 2.3, z))
        k = (y1 - y0) / (x1 - x0)
        p.bar((x0, y0 + 1.05, z), (x1, y1 + 1.05, z), .05, STEEL, caps="01")
        p.bar((x0, y0 + .6, z), (x1, y1 + .6, z), .03, STEEL, caps="01")
        for i in range(6):
            x = x0 + .05 + (x1 - x0 - .1) * i / 5
            y = y0 + (x - x0) * k
            p.box(x - .02, x + .02, y - .02, y + 1.05, z - .02, z + .02, STEEL)


def hall(p):
    for z in (-3.6, 0, 3.6):
        p.box(-6.85, 6.85, 7.82, 8.2, z - .14, z + .14, STEEL, skip="Y")
    for x in (-4.6, 0, 4.6):
        p.box(x - .1, x + .1, 7.9, 8.2, -5.85, 5.85, STEEL, skip="Y")
    for x in (-4.6, 4.6):
        for z in (-3.6, 3.6):
            p.box(x - .25, x + .25, .1, 1.15, z - .25, z + .25, OLIVE, .02)
    y0, y1 = .1, 1.15  # painted band around the hall, between the doors
    for q0, q1 in ((-6.85, -1.6), (1.6, 6.85)):
        p.box(q0, q1, y0, y1, 5.825, 5.85, OLIVE, skip="Z")
    p.box(-6.85, -5.8, y0, y1, -5.85, -5.825, OLIVE, skip="z"), p.box(-4.2, 6.85, y0, y1, -5.85, -5.825, OLIVE, skip="z")
    for q0, q1 in ((-5.85, -5.4), (-3.8, 2.2), (3.8, 5.85)):
        p.box(-6.85, -6.825, y0, y1, q0, q1, OLIVE, skip="x")
    for q0, q1 in ((-5.85, -5.4), (-3.8, 5.85)):
        p.box(6.825, 6.85, y0, y1, q0, q1, OLIVE, skip="X")
    # steel plate on the mezzanine's edge
    for z, s in ((3.6, -1), (-3.6, 1)):
        p.box(-4.6, 4.6, 4.14, 4.54, min(z, z + s * .03), max(z, z + s * .03), STEEL)
    p.box(-4.6, -4.57, 4.14, 4.54, -3.57, 3.57, STEEL), p.box(4.57, 4.6, 4.14, 4.54, -1.9, 3.57, STEEL)
    p.box(2.31, 4.6, 4.14, 4.54, -1.9, -1.87, STEEL)
    stair_side(p)


def octagon(p, r, y0, y1, t, mt):
    for k in range(8):
        with p.at((0, 0, -2.5), ry=45 * k):
            h = r * math.tan(math.pi / 8)
            p.box(-h, h, y0, y1, r - t, r, mt, .01)


def dress(p, path):
    glass = list(panes(path))
    for g in glass:
        window(p, *g)
    for w in WALLS:
        wall(p, *w, glass)
    coping(p, -15.25, -7.15, -6.25, 6.25, 5.0, "Z"), coping(p, -15.25, -7.15, -6.25, 6.0, 4.5, "xz")
    coping(p, 7.15, 15.25, -6.25, 1.25, 5.0, "Z"), coping(p, 7.15, 15.25, -6.25, 1.0, 4.5, "Xz")
    coping(p, -4.3, 4.3, 6.15, 11.3, 4.8, "xX"), coping(p, -15.25, -7.15, -6.25, .25, 8.5, "xzZ")
    coping(p, -7.15, 7.15, -11.15, 6.15, 8.5, "XzZ"), coping(p, -7.15, 7.15, .25, 6.15, 8.5, "x"), coping(p, -7.15, 7.15, -11.15, -6.25, 8.5, "x")
    octagon(p, 7.96, 12.02, 12.14, .3, STEEL), octagon(p, 8.46, 8.12, 8.24, .25, STEEL), octagon(p, 2.45, 12.95, 13.05, .2, STEEL)
    hall(p)
    for x, z, top in ((-6.65, 6.28, 8.3), (6.65, 6.28, 8.3), (-14.6, 6.28, 4.6), (14.6, 1.28, 4.6), (7.28, -10.5, 8.3), (-7.28, -10.5, 8.3)):
        p.cyl((x, 0, z), (x, top, z), .07, OLIVE if top > 5 else METAL, 10)
        for y in range(1, int(top), 2):
            p.box(x - .1, x + .1, y, y + .06, z - .1, z + .1, STEEL)
    # entrance: light under the lintel, yellow-dark feet of the two pillars, its steel edge
    p.box(-1.9, 1.9, 4.34, 4.4, 11.5, 11.65, LIGHT), p.box(-3.26, 3.26, 6.5, 6.66, 11.1, 12.66, STEEL, .02)
    for x in (-2.6, 2.6):
        p.box(x - .64, x + .64, 0, .75, 11.1, 12.74, METAL, .02)
    for x, z in ((-12.3, 3.2), (10.5, -3.4)):  # louvers of the air conditioners
        for i in range(7):
            p.box(x - .85, x + .85, 4.68 + i * .12, 4.72 + i * .12, z + .6, z + .66, METAL)
        p.box(x - .9, x + .9, 4.62, 5.5, z + .595, z + .61, DARK), p.cyl((x, 5.6, z), (x, 5.68, z), .42, DARK, 16)


args = sys.argv[sys.argv.index("--") + 1:]
piece = Piece()
with piece.at(ry=180):
    dress(piece, args[0])
export(piece, "SM_Base_Command_Dress", args[1])
print("PECA SM_Base_Command_Dress |", piece.tris(), "triangulos |", [tuple(round(v, 2) for v in b) for b in piece.bounds()])
