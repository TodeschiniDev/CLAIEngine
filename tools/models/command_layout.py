"""The Command as in the owner's reference pictures, made of the REQ-10/11 kit (base/SM_Base_*): place{} lines.

    python tools/models/command_layout.py <placed.lua> <x> <ground_y> <z>

Replaces the lines of group "Comando kit" in that file (the rest untouched). Front toward +z.
- Raised base: 0.6 m platform around it, steps to the double door, canopy.
- Left wing (x -14..-6) and middle (x -6..6): 2 floors; right wing (x 6..14): 1 floor. Depth z -8..4.
- Middle: hall two floors high with a mezzanine around it, metal stair up, map table, consoles, screen, lockers.
- Left wing: offices, concrete stair to the first floor. Right wing: storage.
- Roof of the 2 floors: the octagonal glass room with its walkway, door toward +x; outside metal stairs: platform ->
  right wing roof -> main roof.
Kit rules (docs/pedidos/REQ-10.md, REQ-11.md Results): walls pivot at their start on the grid line, run along local
+x, outside to local +z; props front -z, pivot bottom centre; tower pieces pivot on the octagon centre, turned k x 45.
yaw a: local +x -> (cos a, -sin a), local +z -> (sin a, cos a).
"""
import math
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ASSETS = os.path.join(ROOT, "..", "ProjetoFOB", "assets", "base")
GROUP = "Comando kit"
FLOOR, PLATFORM = 3.0, 0.6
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


def wide(n):
    return n in ("Wall_Window_Wide", "Wall_Door_Double")


def main(path, cx, gy, cz):
    out = []

    def put(piece, x, y, z, yaw=0):
        out.append('place { name = "ck_%d", archetype = "base/SM_Base_%s", x = %.3f, y = %.3f, z = %.3f, yaw = %d, box = { %.3f, %.3f, %.3f }, group = "%s" }'
                   % ((len(out) + 1, piece, cx + x, y, cz + z, round(yaw) % 360) + box(piece) + (GROUP,)))

    def run(names, y, start, yaw, skip=()):
        """Pieces side by side from 'start' along the yaw's local +x (2 m each, 4 m the wide ones); windows get glass."""
        ux, uz = math.cos(math.radians(yaw)), -math.sin(math.radians(yaw))
        at = 0.0
        for i, n in enumerate(names):
            px, pz = start[0] + ux * at, start[1] + uz * at
            if n and i not in skip:
                put(n, px, y, pz, yaw)
                if n == "Wall_Window":
                    put("Glass_1600x1500", px, y, pz, yaw)
                elif n == "Wall_Window_Wide":
                    put("Glass_3200x1500", px, y, pz, yaw)
            at += 4 if wide(n) else 2

    f0 = gy + PLATFORM  # ground floor level
    f1, roof_low, roof = f0 + FLOOR, f0 + FLOOR, f0 + 2 * FLOOR

    # --- raised base: platform cells around the outline (x -14..14, z -8..4), steps to the door
    for i in range(16):
        put("Platform_Edge", -16 + 2 * i, gy, 6, 0)
        put("Platform_Edge", 16 - 2 * i, gy, -10, 180)
    for i in range(6):
        put("Platform_Edge", 16, gy, 4 - 2 * i, 90)
        put("Platform_Edge", -16, gy, -8 + 2 * i, 270)
    for x in (-2, 0):
        put("Steps", x, gy, 6.9, 0)

    # --- ground floor walls
    run(["Wall", "Wall_Window", "Wall_Window", "Wall",  # left wing, front
         "Wall_Window", "Wall", "Wall_Door_Double", "Wall", "Wall_Window",  # middle
         "Wall", "Wall_Window_Wide", "Wall"], f0, (-14, 4), 0)  # right wing
    run(["Wall", "Wall_Window", "Wall_Window", "Wall",
         "Wall", "Wall_Window", "Wall_Door", "Wall", "Wall_Window", "Wall",
         "Wall", "Wall_Window", "Wall", "Wall"], f0, (14, -8), 180)
    run(["Wall", "Wall_Window", "Wall", "Wall_Window", "Wall", "Wall"], f0, (14, 4), 90)
    run(["Wall", "Wall_Window", "Wall", "Wall_Window", "Wall", "Wall_Window"], f0, (-14, -8), 270)
    run(["Wall_In", "Wall_In", "Wall_In_Door", "Wall_In", "Wall_In_Door", "Wall_In"], f0, (-6, -8), 270)
    run(["Wall_In", "Wall_In", "Wall_In_Door", "Wall_In", "Wall_In", "Wall_In"], f0, (6, -8), 270)
    for x, z in ((-14, -8), (-14, 4), (14, -8), (14, 4)):
        put("Wall_Corner", x, f0, z)

    # --- first floor walls (left wing + middle)
    run(["Wall_Window_Wide", "Wall_Window", "Wall",
         "Wall_Window", "Wall", "Wall_Window_Wide", "Wall", "Wall_Window"], f1, (-14, 4), 0)
    run(["Wall_Window", "Wall", "Wall_Window", "Wall_Window", "Wall", "Wall_Window",
         "Wall", "Wall", "Wall_Window", "Wall"], f1, (6, -8), 180)
    run(["Wall_Window", "Wall", "Wall_Window", "Wall", "Wall_Window", "Wall"], f1, (6, 4), 90)
    run(["Wall", "Wall_Window", "Wall", "Wall_Window", "Wall", "Wall_Window"], f1, (-14, -8), 270)
    run(["Wall_In", "Wall_In", "Wall_In_Door", "Wall_In", "Wall_In", "Wall_In"], f1, (-6, -8), 270)
    for x, z in ((-14, -8), (-14, 4), (6, -8), (6, 4)):
        put("Wall_Corner", x, f1, z)

    # --- slabs: ground; first floor (hall opening x -4..4, z -6..2; stairwell x -12..-8 at the back); roofs
    def void(x, z):
        return -4 <= x < 4 and -6 <= z < 2

    def well(x, z):
        return -12 <= x < -8 and z == -8

    for x in range(-14, 14, 2):
        for z in range(-8, 4, 2):
            put("Floor", x, f0, z)
            if x < 6:
                if not void(x, z) and not well(x, z):
                    put("Floor", x, f1, z)
                put("Floor", x, roof, z)
            else:
                put("Floor", x, roof_low, z)
    put("Floor_Stairwell", -12, f1, -8)
    put("Stairs_Concrete", -8, f0, -8)  # top end at the well's +x end

    # --- the hall: mezzanine edges and rails (gap where the metal stair arrives), stair, furniture, lights
    for start, yaw, skip in (((4, -6), 180, ()), ((-4, 2), 0, ()), ((-4, -6), 270, ()), ((4, 2), 90, (3,))):
        run(["Mezzanine_Edge"] * 4, f1, start, yaw)
        run(["Railing"] * 4, f1, start, yaw, skip)
    put("Stairs_Metal", 4, f0, -6, 0)  # top at x 4 on the east mezzanine, down toward -x
    put("Map_Table", 0, f0, -1)
    put("Console_Desk", -1, f0, -7.4, 180), put("Console_Desk", 1, f0, -7.4, 180)
    put("Wall_Screen", 0, f0 + 2.05, -7.83, 180)
    put("Locker_Row", -5.65, f0, -0.9, 270), put("Locker_Row", -5.65, f0, 3.0, 270)
    for x, z in ((-2, -2), (2, -2), (0, 1)):
        put("Ceiling_Light_Linear", x, roof - 0.2, z)
    for x, z in ((-5, -2), (5, -2), (0, -7), (-5, 3), (5, 3)):
        put("Ceiling_Light_Linear", x, f1 - 0.2, z, 90 if abs(x) == 5 else 0)
    put("Console_Desk", -1, f1, -7.4, 180), put("Console_Desk", 1, f1, -7.4, 180)  # on the back mezzanine

    # --- left wing: offices (both floors); right wing: storage
    for y in (f0, f1):
        put("Desk_Office", -10, y, 0), put("Chair_Office", -10, y, -0.75, 180)
        put("Desk_Office", -10, y, -3.5), put("Chair_Office", -10, y, -4.25, 180)
        put("Cabinet_File", -13.5, y, 2.5, 270), put("Cabinet_File", -13.5, y, 1.8, 270)
        put("Shelf_Metal", -8, y, 3.6)
        for z in (-3, 1):
            put("Ceiling_Light_Linear", -10, y + FLOOR - 0.2, z)
    for x in (8.5, 11.5):
        for z in (-3.5, -0.5):
            put("Shelf_Metal", x, f0, z), put("Shelf_Metal", x, f0, z - 0.55, 180)
    put("Locker_Row", 10, f0, -7.6, 180)
    for x in (8.5, 11.5):
        put("Ceiling_Light_Linear", x, roof_low - 0.2, -2)

    # --- roofs: parapets (gaps where the outside stairs arrive), corners, AC, hatch, mast
    run(["Roof_Parapet"] * 10, roof, (-14, 4), 0)
    run(["Roof_Parapet"] * 10, roof, (6, -8), 180)
    run(["Roof_Parapet"] * 6, roof, (-14, -8), 270)
    run(["Roof_Parapet"] * 6, roof, (6, 4), 90, skip=(5,))
    run(["Roof_Parapet"] * 4, roof_low, (6, 4), 0)
    run(["Roof_Parapet"] * 4, roof_low, (14, -8), 180)
    run(["Roof_Parapet"] * 6, roof_low, (14, 4), 90, skip=(5,))
    for x, z in ((-14, -8), (-14, 4), (6, -8), (6, 4)):
        put("Roof_Parapet_Corner", x, roof, z)
    for x, z in ((14, -8), (14, 4)):
        put("Roof_Parapet_Corner", x, roof_low, z)
    put("AC_Unit", 9, roof_low, -5), put("AC_Unit", 12, roof_low, -5)
    put("Roof_Hatch", -10, roof, -2)
    put("Antenna_Mast", -11, roof, -5)

    # --- the glass room on the middle's roof: walkway around, door toward +x (side 2), consoles, lights
    tx, tz = 0, -2
    put("Tower_Floor", tx, roof, tz)
    for k in range(8):
        a = 45 * k
        if k == 2:
            put("Tower_Door", tx, roof, tz, a), put("Glass_Tower_Door", tx, roof, tz, a)
        else:
            put("Tower_Window", tx, roof, tz, a), put("Glass_Tower", tx, roof, tz, a)
            put("Tower_Walkway", tx, roof, tz, a)
        if k in (0, 4, 5, 6):
            put("Console_Desk_Tower", tx, roof, tz, a)
        put("Tower_LED", tx, roof + FLOOR, tz, a)
    put("Tower_Roof", tx, roof + FLOOR, tz)
    put("Map_Table", tx, roof, tz, 90)
    put("Ceiling_Light_Linear", tx, roof + FLOOR, tz - 1), put("Ceiling_Light_Linear", tx, roof + FLOOR, tz + 1)

    # --- outside: canopy, sign, lamps, banners; metal stairs platform -> right wing roof -> main roof
    put("Door_Canopy", 0, f0, 4.15, 180)
    put("Sign_C01", -10, f0 + 2.3, 4.16, 180)
    put("Wall_Light", -2.4, f0 + 2.6, 4.16, 180), put("Wall_Light", 2.4, f0 + 2.6, 4.16, 180)
    put("Banner", -3, roof - 0.3, 4.2, 180), put("Banner", 3, roof - 0.3, 4.2, 180)
    put("Stairs_Metal", 14, f0, -6, 90), put("Landing_Metal", 14.15, f0, -7.2)
    put("Stairs_Metal", 6, roof_low, -6, 90), put("Landing_Metal", 6.15, roof_low, -7.2)

    keep = [l for l in open(path, encoding="utf-8").read().split("\n") if l.strip() and 'group = "%s"' % GROUP not in l]
    open(path, "w", encoding="utf-8", newline="\n").write("\n".join(keep + out) + "\n")
    print(len(out), "pecas")


if __name__ == "__main__":
    main(sys.argv[1], *map(float, sys.argv[2:5]))
