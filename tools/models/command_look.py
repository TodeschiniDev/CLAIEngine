"""The vitrine's Command in blocks gets the look of the reference pictures: textures, railings, furniture, tower glass.

    python tools/models/command_look.py ../ProjetoFOB/game/maps/vitrine/placed.lua

Touches only lines v_1..v_264, v_283, v_284, v_301 (the blocks, same place and size) and its own cd_*; may run again (cd_* are made anew).
Then command_dress.py (Blender) makes the trims around them. The blocks stay the collision.
"""
import math
import re
import sys

SLAB = "block_tex_floor"
RAILS = set(range(118, 123)) | {161, 162, 179, 180, 181}
OLD_RAILS = {188, 193, 198, 203, 208, 213, 218, 223}  # they cut across the corners of the top floor: ROUND instead
PILLARS = {113, 114, 115, 116}
STEEL = {192, 196, 197, 201, 202, 206, 207, 211, 212, 216, 217, 221, 222, 226, 227, 283, 284}
TRIM = {17, 18, 19, 167, 170, 173, 174} | set(range(182, 188)) | set(range(228, 237))
WALLS = {42, 55}
OUT = set(range(247, 264)) | {246}  # stand-ins for furniture and the mast: real pieces below


def kind(n, old):
    if n in RAILS:
        return "block_rail"
    if n in STEEL:
        return "block_tex_steel"
    if n in TRIM:
        return "block_tex_trim"
    if n in PILLARS:
        return "block_tex_pillar"
    if n in WALLS or old == "block_facade":
        return "block_tex_wall"
    if old == "block_stairs":
        return "block_tex_stairs"
    if old == "block_stairs_open":
        return "block_tex_stairs_open"
    if old == "block_prop":
        return "block_tex_olive"
    return SLAB if old == "block_concrete" else old


SIZE = {"Map_Table": (1.2, .45, .7), "Console_Desk": (1, .6, .4), "Console_Desk_Tower": (1.525, .6, .4), "Locker_Row": (.8, .95, .25),
        "Desk_Office": (.8, .6, .4), "Chair_Office": (.31, .525, .3), "Shelf_Metal": (.6, 1, .25), "Cabinet_File": (.25, .65, .3),
        "Wall_Screen": (1.2, .7, .03), "Banner": (.45, 1.23, .025), "Sign_C01": (.6, .25, .02), "Wall_Light": (.18, .095, .1),
        "Command_Dress": (15, 7, 12)}
G, U, T = 20.1, 24.5, 28.5  # floors: ground, first, tower
PIECES = [  # props: front -z, yaw turns it (Console_Desk_Tower: pivot 3.7 m before its back, which looks +z)
    ("Command_Dress", 0, 20, 0, 180),
    ("Map_Table", 0, G, 1.4, 0), ("Console_Desk", -6.42, G, -1.65, 270), ("Console_Desk", -6.42, G, .4, 270),
    ("Locker_Row", 6.58, G, 3.9, 90), ("Locker_Row", 6.58, G, 2.28, 90), ("Console_Desk", 6.42, G, .3, 90),
    ("Locker_Row", 4.6, G, -5.58, 180), ("Wall_Screen", 1.2, 26.45, -5.84, 180),
    ("Desk_Office", -14.43, G, 2.1, 270), ("Desk_Office", -14.43, G, 4, 270), ("Chair_Office", -13.6, G, 2.2, 290), ("Chair_Office", -13.5, G, 4, 260),
    ("Desk_Office", -10, G, 5.43, 0), ("Chair_Office", -10, G, 4.6, 10), ("Cabinet_File", -11.2, G, 5.53, 0), ("Map_Table", -11, G, -3.4, 0),
    ("Shelf_Metal", -9.62, G, -5.58, 180), ("Shelf_Metal", -8.4, G, -5.58, 180),
    ("Desk_Office", -14.43, U, -3, 270), ("Chair_Office", -13.6, U, -3, 280), ("Console_Desk", -10.5, U, -5.43, 180),
    ("Shelf_Metal", 9, G, -5.58, 180), ("Shelf_Metal", 10.22, G, -5.58, 180), ("Shelf_Metal", 12.4, G, -5.58, 180), ("Shelf_Metal", 13.62, G, -5.58, 180),
    ("Shelf_Metal", 14.58, G, -2.4, 90), ("Shelf_Metal", 14.58, G, -1.18, 90),
    ("Shelf_Metal", -1.83, G, -6.42, 0), ("Shelf_Metal", -.61, G, -6.42, 0), ("Shelf_Metal", .61, G, -6.42, 0), ("Shelf_Metal", 1.83, G, -6.42, 0),
    ("Map_Table", 0, T, -1.2, 0), ("Console_Desk_Tower", -3.1, T, -2.5, 270), ("Console_Desk_Tower", 3.1, T, -2.5, 90),
    ("Banner", -1.25, 28.1, 6.17, 180), ("Banner", 1.25, 28.1, 6.17, 180), ("Sign_C01", -11, 23.3, 6.17, 180),
    ("Wall_Light", -13.9, 23.5, 6.15, 180), ("Wall_Light", -8.1, 23.5, 6.15, 180), ("Wall_Light", 11.6, 23.4, 1.15, 180),
]
BLOCKS = [  # air conditioners on the low roofs: solid (cover), the louvers come with the trims
    ("block_tex_steel", -12.3, 24.5, 3.2, 1, .55, .6), ("block_tex_steel", 10.5, 24.5, -3.4, 1, .55, .6)]


# The railing around all of the top floor (y 28.5): the roof of the body, the walkway, the roof of the left wing. x, z.
ROUND = [(6.95, 5.95), (6.95, 2.43), (8.4, .98), (8.4, -5.98), (6.95, -7.43), (6.95, -10.95), (-6.95, -10.95), (-6.95, -7.43), (-8.33, -6.05),
         (-15.05, -6.05), (-15.05, .05), (-8.4, .05), (-8.4, .98), (-6.95, 2.43), (-6.95, 5.95)]


def tower_panes():
    """x, y, z, yaw, half width, half height: between the posts of the eight sides (middle 0, -2.5; 7 m away)."""
    for k in range(8):
        yaw = 45 * k
        a = math.radians(yaw)
        for s in (-1, 1):
            lo, hi = (.83, 2.74) if k == 0 else (.06, 2.89)  # side 0 has the door to the walkway
            at, half = s * (lo + hi) / 2, (hi - lo) / 2
            yield math.cos(a) * at + math.sin(a) * 7, 29.4, -math.sin(a) * at + math.cos(a) * 7 - 2.5, yaw, half, .95


def line(name, arch, x, y, z, yaw, b, group="Comando"):
    return 'place { name = "%s", archetype = "%s", x = %g, y = %g, z = %g, yaw = %g, box = { %g, %g, %g }, group = "%s" }' % (
        (name, arch, round(x, 3), round(y, 3), round(z, 3), yaw) + tuple(round(v, 3) for v in b) + (group,))


def main(path):
    out = []
    for text in open(path, encoding="utf-8").read().split("\n"):
        m = re.match(r'place \{ name = "(v_|cd_)(\d+)", archetype = "([^"]+)"', text)
        n = int(m.group(2)) if m else 0
        if m and (m.group(1) == "cd_" or n in OUT | OLD_RAILS):
            continue
        if n == 301:  # the mast stood inside the back rooms: on the tower's roof, where the bare pole was
            text = line("v_301", "base/SM_Base_Antenna", 0, 33, -2.5, 0, (.85, 3, .85), "Pátio")
        elif n == 264:  # the papers of the mission: on the new table
            text = re.sub(r"y = [\d.]+", "y = 29.4", text)
        elif m and 'group = "Comando"' in text:
            text = text.replace('"%s"' % m.group(3), '"%s"' % kind(n, m.group(3)), 1)
        if text:
            out.append(text)
    i = 0
    for p, x, y, z, yaw in PIECES:
        i += 1
        out.append(line("cd_%d" % i, "base/SM_Base_" + p, x, y, z, yaw, SIZE[p]))
    for a, x, y, z, hx, hy, hz in BLOCKS:
        i += 1
        out.append(line("cd_%d" % i, a, x, y, z, 0, (hx, hy, hz)))
    for x, y, z, yaw, hw, hh in tower_panes():
        i += 1
        out.append(line("cd_%d" % i, "block_glass_bulletproof", x, y, z, yaw, (hw, hh, .03), "Vidros"))  # the command room: owner, 19/12/2026
    for (xa, za), (xb, zb) in zip(ROUND, ROUND[1:] + ROUND[:1]):
        i += 1
        out.append(line("cd_%d" % i, "block_rail", (xa + xb) / 2, T, (za + zb) / 2, round(math.degrees(math.atan2(za - zb, xb - xa)), 2) % 180,
                        (math.hypot(xb - xa, zb - za) / 2 + .02, .5, .05)))
    open(path, "w", encoding="utf-8", newline="\n").write("\n".join(out) + "\n")
    print(i, "pecas novas;", len(out) - 2, "ao todo")


if __name__ == "__main__":
    main(sys.argv[1])
