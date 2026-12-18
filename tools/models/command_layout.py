"""The Command made of the REQ-10 kit (base/SM_Base_*), as place{} lines for a map's placed.lua.

    python tools/models/command_layout.py <placed.lua> <x> <ground_y> <z>

Replaces the lines of group "Comando kit" in that file (the rest untouched). 16 x 12 m, 2 floors of 3 m, flat roof
with parapet, octagonal glass room on top, interior concrete stair, exterior metal stair to a balcony, canopy over the
double door facing +z. Kit rules (docs/pedidos/REQ-10.md Result): walls pivot at their start on the grid line, run
along local +x, outside to local +z; yaw turns local +x to (cos, -sin), local +z to (sin, cos).
"""
import math
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ASSETS = os.path.join(ROOT, "..", "ProjetoFOB", "assets", "base")
_sizes = {}


def box(piece):  # half sizes of the model (asset_info), as the editor writes them
    if piece not in _sizes:
        info = subprocess.run([os.path.join(ROOT, "engine", "build", "Release", "asset_info.exe"), os.path.join(ASSETS, "SM_Base_%s.fbx" % piece)],
                              capture_output=True, text=True).stdout
        m = re.search(r"largura ([\d.]+), altura ([\d.]+), fundo ([\d.]+)", info)
        if not m:
            sys.exit("sem medidas: " + piece)
        _sizes[piece] = tuple(max(float(v) / 2, 0.01) for v in m.groups())
    return _sizes[piece]

GROUP = "Comando kit"
W, D = 16, 12  # m along x, along z
FLOOR = 3.0
SLAB = 0.2


def main(path, cx, gy, cz):
    out = []

    def put(piece, x, y, z, yaw=0):
        out.append('place { name = "ck_%d", archetype = "base/SM_Base_%s", x = %.3f, y = %.3f, z = %.3f, yaw = %d, box = { %.3f, %.3f, %.3f }, group = "%s" }'
                   % ((len(out) + 1, piece, cx + x, y, cz + z, yaw % 360) + box(piece) + (GROUP,)))

    x0, x1, z0, z1 = -W / 2, W / 2, -D / 2, D / 2
    f0 = gy + SLAB  # ground floor level (top of the slab)

    # One side of the building: the pieces in order from the pivot of its first cell, each 2 m (4 m: "_Wide", "_Double").
    def side(names, y, start, yaw, glass=True):
        a = math.radians(yaw)
        ux, uz = math.cos(a), -math.sin(a)
        at = 0.0
        for n in names:
            px, pz = start[0] + ux * at, start[1] + uz * at
            if n:
                put(n, px, y, pz, yaw)
                if glass and n == "Wall_Window":
                    put("Glass_1600x1500", px, y, pz, yaw)
                if glass and n == "Wall_Window_Wide":
                    put("Glass_3200x1500", px, y, pz, yaw)
            at += 4 if n in ("Wall_Window_Wide", "Wall_Door_Double") else 2

    # Front (+z, yaw 0, from x0), back (-z, yaw 180, from x1), east (+x, yaw 90, from z1), west (-x, yaw 270, from z0).
    sides = {
        0: (("Wall_Window", "Wall", "Wall_Window", "Wall_Door_Double", "Wall_Window", "Wall", "Wall_Window"),
            ("Wall_Window", "Wall_Window_Wide", "Wall", "Wall", "Wall_Window_Wide", "Wall_Window")),
        180: (("Wall_Window", "Wall", "Wall_Window", "Wall_Door", "Wall", "Wall_Window", "Wall", "Wall_Window"),
              ("Wall_Window", "Wall", "Wall_Window", "Wall", "Wall", "Wall_Window", "Wall", "Wall_Window")),
        90: (("Wall_Window", "Wall", "Wall_Window", "Wall", "Wall_Window", "Wall"),
             ("Wall_Window", "Wall", "Wall_Window", "Wall", "Wall_Door", "Wall")),
        270: (("Wall", "Wall_Window", "Wall", "Wall_Window", "Wall", "Wall_Window"),
              ("Wall", "Wall_Window", "Wall", "Wall_Window", "Wall", "Wall_Window")),
    }
    starts = {0: (x0, z1), 180: (x1, z0), 90: (x1, z1), 270: (x0, z0)}
    for level in (0, 1):
        y = f0 + level * FLOOR
        for yaw, rows in sides.items():
            side(rows[level], y, starts[yaw], yaw)
        for x, z in ((x0, z0), (x0, z1), (x1, z0), (x1, z1)):
            put("Wall_Corner", x, y, z)

    # Slabs: ground, first floor (stairwell along the back wall at x -6..-2), roof.
    well = (-6, z0)  # stairwell pivot: hole open to the back wall and to its +x end
    for level, y in ((0, f0), (1, f0 + FLOOR), (2, f0 + 2 * FLOOR)):
        for i in range(W // 2):
            for k in range(D // 2):
                x, z = x0 + 2 * i, z0 + 2 * k
                if level == 1 and k == 0 and x in (well[0], well[0] + 2):
                    continue
                put("Floor", x, y, z)
    put("Floor_Stairwell", well[0], f0 + FLOOR, well[1])
    put("Stairs_Concrete", well[0] + 4, f0, well[1])  # top end at the well's +x end, down toward -x

    # Inside, ground floor: a wall across at z -2 on each side of the hall, one door in each.
    for x, n in ((-8, "Wall_In"), (-6, "Wall_In_Door"), (-4, "Wall_In"), (2, "Wall_In"), (4, "Wall_In_Door"), (6, "Wall_In")):
        put(n, x, f0, -2)
    for x, n in ((-8, "Wall_In"), (-6, "Wall_In_Door"), (2, "Wall_In_Door"), (4, "Wall_In"), (6, "Wall_In")):
        put(n, x, f0 + FLOOR, 2)
    for x, z in ((-2, 0), (2, 0)):
        put("Column", x, f0, z)

    # Roof: parapet on every wall, corners, AC units, mast; the glass room in the middle (one side left open: the way in).
    roof = f0 + 2 * FLOOR
    for yaw, (sx, sz) in starts.items():
        a = math.radians(yaw)
        n = (W if yaw in (0, 180) else D) // 2
        for i in range(n):
            put("Roof_Parapet", sx + math.cos(a) * 2 * i, roof, sz - math.sin(a) * 2 * i, yaw)
    for x, z in ((x0, z0), (x0, z1), (x1, z0), (x1, z1)):
        put("Roof_Parapet_Corner", x, roof, z)
    put("Tower_Floor", 0, roof, 0)
    for k in range(8):
        if k == 4:
            continue
        put("Tower_Window", 0, roof, 0, 45 * k)
        put("Glass_Tower", 0, roof, 0, 45 * k)
    put("Tower_Roof", 0, roof, 0)
    put("AC_Unit", -6, roof, -4), put("AC_Unit", 6, roof, -4)
    put("Antenna_Mast", 6, roof, 0)

    # Outside: canopy over the double door, sign, lamps, banners; metal stair up the east side to a balcony and door.
    put("Door_Canopy", 0, f0, z1 + 0.15, 180)
    put("Sign_C01", -5, f0 + 2.4, z1 + 0.19, 0)  # its letters read from local +z (turned 180 they came out mirrored)
    put("Wall_Light", -2.3, f0 + 2.6, z1 + 0.16, 180), put("Wall_Light", 2.3, f0 + 2.6, z1 + 0.16, 180)
    put("Banner", -3, roof - 0.3, z1 + 0.2, 180), put("Banner", 3, roof - 0.3, z1 + 0.2, 180)
    put("Stairs_Metal", x1, f0, -2, 90)  # top end at z -2 (first floor), down toward +z
    for z in (-2, -4):
        put("Balcony", x1, f0 + FLOOR, z, 90)
        put("Railing", x1 + 1.3, f0 + FLOOR, z, 90)
    put("Railing_Corner", x1 + 1.3, f0 + FLOOR, -6, 90)

    keep = [l for l in open(path, encoding="utf-8").read().split("\n") if l.strip() and 'group = "%s"' % GROUP not in l]
    open(path, "w", encoding="utf-8", newline="\n").write("\n".join(keep + out) + "\n")
    print(len(out), "pecas")


if __name__ == "__main__":
    main(sys.argv[1], *map(float, sys.argv[2:5]))
