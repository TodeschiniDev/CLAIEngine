"""REQ-06: prefab building kit, 2 m grid, 3 m storey. Walls run +X, outside +Z.
blender -b --factory-startup --python tools/models/req06_prefab.py -- [out] [name filter]"""
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from prop_kit import mat, piece, run

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "inbox", "REQ-06")
PAN = mat("M_Prefab_Outside", "T_Prefab_Panel", tile=(2, 3))
INN = mat("M_Prefab_Inside", "T_Prefab_Inner", tile=(2, 3))
CON = mat("M_Prefab_Concrete", "T_Prefab_Concrete", tile=2)
ROF = mat("M_Prefab_Roof", "T_Prefab_Roof", tile=2)
MET = mat("M_Prefab_Metal", "T_Prefab_Metal", tile=2)
GLS = mat("M_Prefab_Glass", color=(0.36, 0.43, 0.47))
GHG = mat("M_Prefab_Pale", color=(0.74, 0.80, 0.76))  # greenhouse sheet
CEI = mat("M_Prefab_Ceiling", color=(0.80, 0.79, 0.74))

T = .15
WIN = (.5, 1.5, .9, 2.2)
DOOR = (.3, 1.7, 0, 2.3)


def over(y):
    """Above the first storey the panel texture starts again at 1 m: no skirting or ground dirt up there."""
    return y if y < 3 else y - 2


def ext(name, limit, w, h, holes=(), high=False, tw=.06):
    def build(p):
        p.wall(0, w, 0, h, -T, T, PAN, INN, MET, holes=holes, trim=MET if holes else None, tw=tw, cuts=(3,),
               vfix=(lambda y: y + 1) if high else over)
    piece(name, limit, (w, h, .30), 0.01)(build)
    return build


wall = ext("SM_Prefab_Wall", 100, 2, 3)
wall_open = ext("SM_Prefab_Wall_OpenWindow", 200, 2, 3, [WIN])
wall_door = ext("SM_Prefab_Wall_Door", 200, 2, 3, [DOOR])
wall_half = ext("SM_Prefab_Wall_Half", 80, 1, 3)
ext("SM_Prefab_Wall_Top_1m", 60, 2, 1, high=True)
ext("SM_Prefab_Wall_Top_2m", 60, 2, 2, high=True)
ext("SM_Prefab_Wall_Wide", 300, 6, 5, [(.5, 5.5, 0, 3.8)], tw=.15)
ext("SM_Prefab_Wall_Dock", 300, 4, 4, [(.3, 3.7, 0, 3.2)], tw=.12)


def sash(p):
    x0, x1, y0, y1 = WIN
    for a, b in ((y0, y0 + .04), (y1 - .04, y1)):
        p.box(x0, x1, a, b, -.03, .03, MET, skip="xX" + ("y" if a == y0 else "Y"))
    for a, b in ((x0, x0 + .04), (x1 - .04, x1)):
        p.box(a, b, y0 + .04, y1 - .04, -.03, .03, MET, skip="yY" + ("x" if a == x0 else "X"))


@piece("SM_Prefab_Wall_Window", 250, (2, 3, .30), 0.01)
def wall_window(p):
    wall_open(p)
    sash(p)
    p.box(.54, 1.46, .94, 2.16, -.012, .012, GLS, skip="xXyY")


@piece("SM_Prefab_Wall_Window_Broken", 250, (2, 3, .30), 0.01)
def wall_window_broken(p):
    wall_open(p)
    sash(p)
    rnd = random.Random(3)
    x0, x1, y0, y1 = .54, 1.46, .94, 2.16
    for a, d, n, length in (((x0, y0), (1, 0), (0, 1), x1 - x0), ((x1, y1), (-1, 0), (0, -1), x1 - x0),
                            ((x1, y0), (0, 1), (-1, 0), y1 - y0), ((x0, y1), (0, -1), (1, 0), y1 - y0)):
        s = rnd.uniform(.02, .08)
        while s < length - .12:
            w, h, m = rnd.uniform(.09, .17), rnd.uniform(.035, .055), rnd.uniform(.2, .8)
            at = lambda along, inn: (a[0] + d[0] * along + n[0] * inn, a[1] + d[1] * along + n[1] * inn, 0)
            p.face([at(s, 0), at(min(s + w, length - .02), 0), at(s + w * m, h)], GLS, (0, 0, -1))
            s += w + rnd.uniform(.03, .15)


@piece("SM_Prefab_Door_Leaf", 200, (1.40, 2.30, .08), 0.01)
def door_leaf(p):
    p.box(0, 1.40, 0, 2.30, -.03, .03, MET, bevel=.006)
    for s in (-1, 1):
        for y0, y1 in ((.15, .95), (1.20, 2.15)):
            p.box(.15, 1.25, y0, y1, *sorted((s * .03, s * .034)), PAN if s > 0 else INN, skip="z" if s > 0 else "Z", off=(.1, .2))
        p.box(1.17, 1.33, 1.04, 1.075, *sorted((s * .03, s * .04)), GLS, skip="z" if s > 0 else "Z")


@piece("SM_Prefab_Wall_Low", 60, (2, .90, .30), 0.01)
def wall_low(p):
    p.box(0, 2, 0, .84, -T, T, PAN, skip="YZz")
    p.face([(0, 0, T), (2, 0, T), (2, .84, T), (0, .84, T)], PAN, (1, .4, 0))
    p.face([(0, 0, -T), (2, 0, -T), (2, .84, -T), (0, .84, -T)], INN, (1, .4, 0))
    p.box(0, 2, .84, .90, -T, T, MET)


@piece("SM_Prefab_Frame", 200, (2, 3, .20), 0.01)
def frame(p):
    for x0, x1 in ((0, .08), (1.92, 2)):
        p.box(x0, x1, 0, 2.86, -.10, .10, MET, skip="yY")
    p.box(0, 2, 2.86, 3, -.10, .10, MET)
    for x0, x1, s in ((.08, .38, 1), (1.92, 1.62, -1)):  # small corner braces: the span stays open
        p.extrude([(x0, 2.56), (x0, 2.86), (x1, 2.86)], 2, -.03, .03, MET)


def corner(h):
    def build(p):
        e = .17
        p.box(-e, e, 0, h, -e, e, MET, bevel=.02, flat="yY")
    return build


corner3 = corner(3)
piece("SM_Prefab_Corner", 60, (.34, 3, .34), 0.01)(corner3)
piece("SM_Prefab_Corner_1m", 60, (.34, 1, .34), 0.01)(corner(1))
piece("SM_Prefab_Corner_2m", 60, (.34, 2, .34), 0.01)(corner(2))


def inner(name, w, holes=()):
    def build(p):
        p.wall(0, w, 0, 3, -.10, .10, INN, INN, MET if holes else INN, holes=holes, trim=MET if holes else None)
    piece(name, 120, (w, 3, .20), 0.01)(build)
    return build


inner("SM_Prefab_Inner", 2)
inner("SM_Prefab_Inner_Door", 2, [DOOR])
inner("SM_Prefab_Inner_Half", 1)


@piece("SM_Prefab_Floor", 30, (2, .20, 2), 0.01)
def floor(p):
    p.box(0, 2, -.20, 0, 0, 2, CON)


# The inner half of the top stays 2 cm lower, under the wall: in a doorway it would flicker with the floor.
@piece("SM_Prefab_Foundation", 40, (2, 1, .40), 0.01)
def foundation(p):
    p.extrude([(-1, -.15), (-1, .25), (-.03, .25), (0, .22), (0, 0), (-.02, 0), (-.02, -.15)], 0, 0, 2, CON)


@piece("SM_Prefab_Foundation_Corner", 40, (.25, 1, .25), 0.01)
def foundation_corner(p):
    """Fills the outer corner between two foundations: pivot on the corner of the grid, goes to +X and +Z."""
    c = .03
    p.box(0, .25, -1, 0, 0, .25, CON, bevel=c, flat="xzy")


@piece("SM_Prefab_Roof", 40, (2, .20, 2), 0.01)
def roof(p):
    p.box(0, 2, 0, .165, 0, 2, ROF, skip="y")
    p.face([(0, 0, 0), (2, 0, 0), (2, 0, 2), (0, 0, 2)], CEI, (1, 1, 1))
    for x in (.5, 1.5):  # standing laps, 1 m apart across neighbours
        p.box(x - .03, x + .03, .165, .20, 0, 2, ROF, skip="y")


@piece("SM_Prefab_Roof_Glass", 60, (2, .10, 2), 0.01)
def roof_glass(p):
    for x0, x1 in ((.04, .98), (1.02, 1.96)):
        p.box(x0, x1, .02, .06, 0, 2, GHG, skip="xX")
    for x0, x1 in ((0, .04), (.98, 1.02), (1.96, 2)):
        p.box(x0, x1, .0, .10, 0, 2, MET)


# Beam of the roof edge: its lip hangs 6 cm outside over the joint with the wall; seen from inside it stays 1 cm above the ceiling.
EDGE = [(.01, -.12), (.01, .158), (-.06, .158), (-.06, .18), (.31, .18), (.34, .15), (.34, -.12)]


@piece("SM_Prefab_Roof_Edge", 60, (2, .40, .30), 0.01)
def roof_edge(p):
    p.extrude(EDGE, 0, 0, 2, MET)


@piece("SM_Prefab_Roof_Edge_Corner", 60, None)
def roof_edge_corner(p):
    """Cap over the meeting of two edges: pivot on the corner of the grid, outside to +X and +Z."""
    a, b = -.135, .195
    p.box(a, b, .012, .355, a, b, MET, bevel=.015, flat="y")
    # the lip goes on around the corner, outside the walls only
    p.extrude([(b, -.135), (b, b), (-.135, b), (-.135, .172), (.172, .172), (.172, -.135)], 1, -.065, .012, MET)


@piece("SM_Prefab_Step", 20, (2, .20, .60), 0.01)
def step(p):
    p.extrude([(0, 0), (0, .60), (.18, .60), (.20, .58), (.20, 0)], 0, 0, 2, CON)


if __name__ == "__main__":
    run(OUT)
