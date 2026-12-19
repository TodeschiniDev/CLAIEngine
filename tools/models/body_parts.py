"""Boots, gloves and the shirt's standing collar of hero_body.py (left side; the right one is its mirror). Blender axes, metres."""
import math

from mathutils import Vector

import body_shape as B

LEATHER, SOLE, LACE, GLOVE, PAD, SKIN, CLOTH, WEB, METAL = (62, 59, 48), (34, 34, 33), (30, 30, 29), (56, 54, 43), (44, 44, 42), (150, 106, 84), (43, 43, 45), (66, 63, 48), (72, 73, 75)
# the foot: along it, half width, top
FOOT = [(.086, .022, .062), (.074, .036, .092), (.045, .042, .118), (.005, .044, .132), (-.035, .045, .122), (-.08, .048, .097), (-.13, .052, .079), (-.17, .051, .076), (-.200, .043, .070), (-.217, .030, .058), (-.224, .016, .044)]
SHAFT = [(.06, .044, .050, .092, .028), (.11, .047, .053, .092, .028), (.16, .053, .058, .092, .028), (.200, .058, .063, .092, .027), (.212, .062, .067, .092, .027), (.228, .062, .067, .092, .027), (.234, .056, .061, .092, .027)]
MIDDLE = .093


def chain(points, radii, seg=14):
    """A round limb through points, closed at both ends."""
    rings = []
    last = len(points) - 1
    for i, (q, r) in enumerate(zip(points, radii)):
        along = (points[min(i + 1, last)] - points[max(i - 1, 0)]).normalized()
        a = along.cross(Vector((0, 0, 1)) if abs(along.z) < .9 else Vector((0, 1, 0))).normalized()
        b = along.cross(a)
        turns = [(q - along * r * k, r * w) for k, w in ((.8, .55), (.4, .88))] if i == 0 else []
        turns += [(q, r)] + ([(q + along * r * k, r * w) for k, w in ((.4, .88), (.8, .55))] if i == last else [])
        rings += [[c + (a * math.cos(t) + b * math.sin(t)) * w for t in (2 * math.pi * k / seg for k in range(seg))] for c, w in turns]
    return B.tube(rings)


def foot(grow=0.0, low=.013, high=None, power=2.6, seg=28):
    rings = []
    for y, w, top in B.eased(FOOT, 3):
        z1 = high if high is not None else top
        c, h = (low + z1) / 2, (z1 - low) / 2
        rings.append([Vector((MIDDLE + (w + grow) * a, y + (grow if y > 0 else -grow) * (abs(y) > .07), c + h * b)) for a, b in (B.rounded(2 * math.pi * i / seg, power) for i in range(seg))])
    return B.tube(rings)


def laces():
    """Pairs of points: across the tongue, up the front of the boot."""
    out, at = [], [(-.098, .096), (-.080, .106), (-.062, .115), (-.046, .128), (-.036, .146), (-.032, .166), (-.034, .186)]
    for (y0, z0), (y1, z1) in zip(at, at[1:]):
        for s in (1, -1):
            out.append((Vector((MIDDLE - .020 * s, y0 + .006, z0 - .002)), Vector((MIDDLE, (y0 + y1) / 2 - .004, (z0 + z1) / 2 + .004)), Vector((MIDDLE + .020 * s, y1 + .006, z1 - .002))))
    return out


def boot():
    parts = [B.upright(SHAFT, seg=32), foot(), foot(.003, .0, .024, 4)]
    parts += [chain(q, (.0028,) * 3, 8) for q in laces()]
    parts.append(B.tube([[Vector((MIDDLE + a * 1.0, .027 + b, z)) for a, b in ((.0655 * c, .0705 * d) for c, d in (B.rounded(2 * math.pi * i / 32) for i in range(32)))] for z in (.205, .223)]))
    return parts


def boot_colour(q):
    if q.z < .0255:
        return SOLE
    if any(min((q - (a + (b - a) * t)).length for a, b in ((l[0], l[1]), (l[1], l[2])) for t in (0, .25, .5, .75, 1)) < .0062 for l in laces()):
        return LACE
    if q.z > .203 or (q.y < -.02 and abs(q.x - MIDDLE) < .019 and q.z > .098):  # the padded rim and the tongue
        return tuple(v * .72 for v in LEATHER)
    if q.z < .105 and min(abs(q.y + .158 + (q.z - .05) * .3), abs(q.y - .050)) < .0016 or q.y > -.02 and abs(q.z - .118 - q.y * .25) < .0016:  # sewn panels
        return tuple(v * .55 for v in LEATHER)
    return tuple(v * 1.1 for v in LEATHER) if q.y < -.165 or q.y > .055 and q.z < .1 else LEATHER


def hand(bones):
    """`bones`: name -> (head, tail) of the left hand in the rest pose."""
    b = lambda n: bones["LeftHand" + n]
    parts = []
    for name, r in (("Index", .0112), ("Middle", .0115), ("Ring", .0108), ("Pinky", .0096)):
        p = [b(name + "1")[0], b(name + "2")[0], b(name + "3")[0], b(name + "3")[1]]
        base = p[0] + (bones["LeftHand"][0] - p[0]) * .45
        parts.append(chain([base, p[0], (p[0] + p[1]) / 2, p[1], (p[1] + p[2]) / 2, p[2], p[3] - (p[3] - p[2]).normalized() * r * .7], (r * 1.15, r * 1.22, r * 1.04, r * 1.08, r * .96, r * .98, r * .78)))
    p = [b("Thumb1")[0], b("Thumb2")[0], b("Thumb3")[0], b("Thumb3")[1]]
    parts.append(chain([p[0] + (bones["LeftHand"][0] - p[0]) * .4, p[0], (p[0] + p[1]) / 2, p[1], p[2], p[3]], (.016, .0185, .0165, .0145, .0125, .0095)))
    w, i1, p1 = bones["LeftHand"][0], b("Index1")[0], b("Pinky1")[0]
    rings = []
    for t, half, deep in ((-.22, .031, .027), (-.05, .030, .025), (.12, .034, .022), (.4, .043, .0205), (.7, .048, .018), (.95, .047, .0145), (1.05, .042, .010)):  # wrist to knuckles
        c = w + ((i1 + p1) / 2 - w) * t
        rings.append([Vector((c.x, c.y + half * u, c.z + deep * v)) for u, v in (B.rounded(2 * math.pi * k / 24, 2.5) for k in range(24))])
    parts.append(B.tube(rings))
    for x, r in ((w.x - .020, .034), (w.x - .004, .0335)):  # the cuff's hem and strap
        parts.append(B.tube([[Vector((x + d, w.y + r * 1.02 * u, w.z + r * .9 * v)) for u, v in (B.rounded(2 * math.pi * k / 24, 2.2) for k in range(24))] for d in (-.006, .006)]))
    for name in ("Index", "Middle", "Ring", "Pinky"):  # the guard over the knuckles
        q = b(name + "1")[0] + Vector((-.002, 0, .0125))
        parts.append(chain([q + Vector((-.012, 0, -.002)), q, q + Vector((.010, 0, -.003))], (.0075, .0088, .0072), 10))
    return parts


def hand_colour(bones):
    tips = {n: bones["LeftHand" + n + "2"] for n in ("Index", "Middle", "Ring", "Pinky")}
    cut = {n: h.x + (t.x - h.x) * .35 for n, (h, t) in tips.items()}
    where = {n: h.y for n, (h, t) in tips.items()}
    t2, t3 = bones["LeftHandThumb2"], bones["LeftHandThumb3"]
    along = (t3[1] - t2[0]).normalized()
    knuckle = [bones["LeftHand" + n + "1"][0] for n in tips]
    wrist = bones["LeftHand"][0]

    def colour(q):
        if (q - t2[0]).dot(along) > (t3[0] - t2[0]).length * .75 and (q - t3[0]).length < .05 and q.y < t2[0].y + .012:
            return SKIN
        n = min(where, key=lambda k: abs(where[k] - q.y))
        if q.x > cut[n]:
            return SKIN
        if q.z > wrist.z + .011 and any((Vector((q.x, q.y, 0)) - Vector((k.x - .002, k.y, 0))).length < .018 for k in knuckle):
            return PAD
        return PAD if q.x < wrist.x + .003 else GLOVE
    return colour


def collar(seg=44):
    """The shirt's collar, standing close round the balaclava's neck, open in a V in front."""
    rings = []
    for a, b, z, dip in ((.090, .093, 1.460, 0), (.097, .099, 1.472, .1), (.091, .094, 1.500, .6), (.082, .085, 1.542, 1), (.080, .083, 1.546, 1), (.077, .080, 1.542, 1), (.086, .088, 1.480, .2)):
        ring = []
        for c, d in (B.rounded(2 * math.pi * i / seg, 2.1) for i in range(seg)):
            front = max(0, -d - .55) / .45
            ring.append(Vector((a * c, .014 + b * d, z + .008 * d - .036 * dip * front ** 1.3)))
        rings.append(ring)
    return B.tube(rings)


def across(table, v):
    """The measures of a table at one height (or place along the arm)."""
    for a, b in zip(table, table[1:]):
        lo, hi = sorted((a, b), key=lambda r: r[0])
        if lo[0] <= v <= hi[0]:
            t = (v - lo[0]) / (hi[0] - lo[0])
            return [x + (y - x) * t for x, y in zip(lo, hi)]


def band(place, v, half, s=1, off=.005, seg=22):
    """A strap round the torso, a leg or an arm: open band with turned edges."""
    rings = []
    for d, out in ((-half, -.004), (-half * .94, off), (half * .94, off), (half, -.004)):
        ring = []
        for i in range(seg):
            t = 2 * math.pi * i / seg
            if place == "arm":
                _, b, h, cy, cz = across(B.ARM, v)
                c, e = B.rounded(t, 2.1)
                ring.append(Vector((s * (v + d), cy + (b + out) * c, cz + (h + out) * e)))
            else:
                _, a, b, cx, cy = across(B.TORSO if place == "torso" else B.LEG, v)
                c, e = B.rounded(t)
                ring.append(Vector((s * (cx + (a + out) * c), cy + (b + out) * e, v + d)))
        rings.append(ring)
    vs, fs = B.tube(rings)
    return vs, fs[:-2]


def block(c, out, up, wide, tall, deep):
    """A buckle: a small box with a sloped rim, on a strap."""
    out, up = out.normalized(), up.normalized()
    side = up.cross(out)
    return B.tube([[c + out * d + side * wide / 2 * a * k + up * tall / 2 * b * k for a, b in ((-1, -.7), (-.8, -1), (.8, -1), (1, -.7), (1, .7), (.8, 1), (-.8, 1), (-1, .7))] for d, k in ((-.003, 1), (deep * .7, 1), (deep, .86))])


LEGS, ARMS = ((.745, .013), (.665, .013), (.565, .010), (.465, .011), (.355, .011), (.235, .011)), ((.335, .012), (.405, .009), (.555, .009), (.68, .009))


def straps():
    """(bands, buckles) of the waist, the legs and the arms."""
    bands, metal = [band("torso", 1.003, .0235, off=.011, seg=36)], []
    for s in (1, -1):
        bands += [band("leg", z, h, s) for z, h in LEGS] + [band("arm", x, h, s) for x, h in ARMS]
        for z, h in LEGS:
            _, a, b, cx, cy = across(B.LEG, z)
            t = math.radians(-40 if z > .6 else 8)  # thighs: in front; lower: outside
            c, e = B.rounded(t)
            metal.append(block(Vector((s * (cx + (a + .005) * c), cy + (b + .005) * e, z)), Vector((s * c / a, e / b, 0)), Vector((0, 0, 1)), .036 if z > .6 else .024, h * 2.5, .007))
    metal += [block(Vector((s * .022, .0075 - .131 - .009, 1.003)), Vector((0, -1, 0)), Vector((0, 0, 1)), .036, .056, .011) for s in (1, -1)]
    metal.append(block(Vector((0, .0075 - .131 - .009, 1.003)), Vector((0, -1, 0)), Vector((0, 0, 1)), .03, .030, .0085))
    return bands, metal
