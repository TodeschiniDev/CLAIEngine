"""The turning lantern of the antenna (beacon{ head }): an open drum that lets the light out on one side only, in a fork.

    blender -b --factory-startup --python tools/models/beacon_head.py -- <assets/base>

Middle of the light at 0, front -z, the drum already tilted 0.5 rad down; the fork's foot lands on the mast (0.3 m below).
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from prop_kit import Piece, export, mat  # noqa: E402

OUT = mat("M_Olive", "T_Base_Olive", tile=1)
IN = mat("M_Inside", color=(.55, .56, .55))
STEEL = mat("M_Steel", "T_Base_Steel", tile=1)
R, BACK, FRONT, N = .27, .24, -.36, 16  # m

p = Piece()
with p.at(rx=-math.degrees(.5)):
    def ring(r, z):
        return [(r * math.cos(2 * math.pi * i / N), r * math.sin(2 * math.pi * i / N), z) for i in range(N)]
    a, b, c, d = ring(R, BACK), ring(R, FRONT), ring(R - .03, BACK - .03), ring(R - .03, FRONT)
    for i in range(N):
        j = (i + 1) % N
        p.face([a[i], a[j], b[j], b[i]], OUT, (0, 0, 0), True)
        p.face([c[i], c[j], d[j], d[i]], IN, None, True)
        p.face([b[i], b[j], d[j], d[i]], STEEL, (0, 0, 0))
    p.face(a, OUT, (0, 0, 0)), p.face(c, IN, (0, 0, BACK))
    p.cyl((0, 0, BACK), (0, 0, BACK + .09), .16, STEEL, 12, r1=.11, caps="1")
    for z in (.1, -.2):  # bands
        p.cyl((0, 0, z - .02), (0, 0, z + .02), R + .015, STEEL, N, caps="")
for s in (-1, 1):
    p.box(s * .31 - .02, s * .31 + .02, -.36, .05, -.05, .05, STEEL, .006)
    p.cyl((s * .25, 0, 0), (s * .35, 0, 0), .045, STEEL, 10)
p.box(-.33, .33, -.4, -.36, -.06, .06, STEEL, .006)
p.cyl((0, -.52, 0), (0, -.4, 0), .07, STEEL, 12)
out = sys.argv[sys.argv.index("--") + 1]
export(p, "SM_Base_Beacon_Head", out)
print("PECA SM_Base_Beacon_Head |", p.tris(), "triangulos |", p.bounds())
