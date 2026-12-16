"""REQ-06: the 5 textures of the prefab building kit. Same CC0 photos as base_textures.py.
python tools/textures/prefab_textures.py [out]   Default: inbox/REQ-06. Prints "ok".
Panel and Inner cover 2 m x 3 m (one storey: v = height from the floor); Concrete, Roof 2 m; Metal 2 m."""
import sys

import numpy as np
import texlib as T

OUT = sys.argv[1] if len(sys.argv) > 1 else T.ROOT + "/inbox/REQ-06"
rng = np.random.default_rng(6)
S = 1024
PU, PV = S / 2, S / 3  # pixels per metre
up = (np.arange(S)[::-1] + 0.5) / PV  # height of each row above the floor, m


def joints(soft=1.5):
    """Vertical joints each metre (on the piece edges too), one at floor level."""
    v = np.broadcast_to(T.line(0, PU, 2.0, soft=soft), (S, S))
    h = np.broadcast_to(T.line(S - .5, S, 1.6, soft=soft)[:, None], (S, S))
    return np.maximum(v, h)


# outside: grey-green sandwich panel, wide shallow ribs, joints, dirt rising from the ground
u = np.arange(S) / PU
rib = np.broadcast_to(np.clip(np.sin(2 * np.pi * 4 * u + np.pi / 2) * 4, -1, 1), (S, S))
j = joints()
c = T.photo("PaintedMetal004")
sat = (c.max(-1) - c.min(-1)) / (c.max(-1) + .01)
bare = T.blur(np.clip((.45 - sat) / .25, 0, 1), 1.2)
low = np.clip(1 - up / .55, 0, 1)[:, None] ** 1.5
wear = bare * (.10 + .55 * low)
dirt = low * np.clip(.55 + .3 * T.noise(rng, (60, 25)), 0, 1)
cloud = T.noise(rng, 150)
rgb = T.tint((128, 139, 125), 1 + .02 * cloud + .012 * T.noise(rng, (160, 8)) + .015 * rib)
rgb = T.mix(T.mix(rgb, T.tint((138, 138, 132), np.ones((S, S))), wear), T.tint((98, 92, 78), 1 + .04 * cloud), dirt * .45)
screw = np.zeros((S, S))  # 2 cm heads beside the joints, low contrast
yy, xx = np.mgrid[0:S, 0:S]
for x in (.06, .94, 1.06, 1.94):
    for y in np.arange(.15, 3, .45):
        screw = np.maximum(screw, np.clip(1.6 - np.hypot(xx / PU - x, (S - yy) / PV - y) / .011, 0, 1))
rgb *= (1 - .42 * j - .12 * screw)[..., None]
T.save(OUT, "T_Prefab_Panel", rgb, 1.6 * T.blur(rib, 2) - 3 * j + 1.2 * screw - .6 * wear, .56 + .25 * dirt + .03 * cloud, .7)

# inside: light smooth panel, soft joints, darker skirting
j = joints(2.5)
skirt = np.broadcast_to((up < .11)[:, None], (S, S)).astype(float)
cloud = T.noise(rng, 170)
rgb = T.tint((196, 192, 178), 1 + .012 * cloud + .008 * T.noise(rng, 14))
rgb = T.mix(rgb, T.tint((112, 114, 108), 1 + .02 * cloud), skirt) * (1 - .16 * j)[..., None]
T.save(OUT, "T_Prefab_Inner", rgb, -1.6 * j + 2 * T.blur(skirt, 1), .68 + .03 * cloud, .6)

# concrete: floor, foundation, steps
d = T.detail("Concrete032", fine=1.4)
rgb = T.tint((150, 148, 141), 1 + .04 * d + .02 * T.noise(rng, 110))
T.save(OUT, "T_Prefab_Concrete", rgb, .6 * d, .78 + .04 * d, .5)

# roof: pale grey membrane, welded laps each metre, rain stains
lap = np.broadcast_to(T.line(0, PU, 3, soft=2)[:, None], (S, S))
stain = np.clip(T.noise(rng, 70) * .5 + T.noise(rng, 26) * .35 - .35, 0, 1)
rgb = T.mix(T.tint((150, 154, 150), 1 + .02 * T.noise(rng, 130)), T.tint((122, 122, 112), 1 + .03 * T.noise(rng, 20)), stain * .22)
T.save(OUT, "T_Prefab_Roof", rgb * (1 - .13 * lap)[..., None], 1.5 * T.blur(lap, 2) + .3 * T.noise(rng, 18), .8 + .08 * stain, .6)

# trim metal: darker green, little wear
b = bare * .3
cloud = T.noise(rng, 140)
rgb = T.mix(T.tint((112, 122, 112), 1 + .03 * cloud), T.tint((140, 142, 140), np.ones((S, S))), b)
T.save(OUT, "T_Prefab_Metal", rgb, -1.2 * b, .5 + .04 * cloud, .7)
print("ok")
