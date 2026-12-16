"""REQ-07: the 3 new textures of what goes inside the buildings; the other T_Base_* come from base_textures.py.
python tools/textures/contents_textures.py [out]   Default: inbox/REQ-07. Prints "ok".
T_Base_Ore 1 m, T_Base_Leaf 1 m (both tile); T_Base_Map = one sheet, 0..1, no words on it."""
import sys

import numpy as np
import texlib as T

OUT = sys.argv[1] if len(sys.argv) > 1 else T.ROOT + "/inbox/REQ-07"
rng = np.random.default_rng(7)
S = 1024

# grey rock with blue-green ore in veins and pockets
d = T.detail("Concrete032", fine=1.2)
lump = .6 * T.noise(rng, 45) + .4 * T.noise(rng, 16)
vein = np.clip(1 - np.abs(T.noise(rng, 50)) / .10, 0, 1) * np.clip(T.noise(rng, 90) * .8 + .6, 0, 1)
ore = T.blur(np.clip(vein + np.clip(T.noise(rng, 24) * 1.4 - 2.0, 0, 1), 0, 1), 1.2)
rgb = T.mix(T.tint((122, 120, 115), 1 + .05 * d + .06 * lump), T.tint((46, 138, 136), 1 + .10 * d + .10 * lump), ore)
T.save(OUT, "T_Base_Ore", rgb, 5 * lump + 1.2 * d + 2 * ore, .85 - .45 * ore + .03 * d, .7)

# foliage: mottled green with soft darker gaps, no fine grain
a, b = T.noise(rng, 34), T.noise(rng, (14, 9))
gap = np.clip(T.noise(rng, 20) - 1.0, 0, 1)
rgb = T.mix(T.tint((80, 104, 62), 1 + .10 * a + .07 * b), T.tint((44, 62, 36), 1 + .05 * a), T.blur(gap, 2) * .8)
T.save(OUT, "T_Base_Leaf", rgb, 3 * b - 4 * gap, .75 + .03 * a, .6)

# topographic map: paper, woods, contour lines, stream, road, buildings, a red route; folds
yy, xx = np.mgrid[0:S, 0:S] / S
h = T.noise(rng, 130) + 2.2 * (xx - .4) - 1.2 * (yy - .5) ** 2
rgb = T.tint((214, 205, 178), 1 + .015 * T.noise(rng, 90))
rgb = T.mix(rgb, T.tint((158, 176, 132), np.ones((S, S))), np.clip((T.noise(rng, 70) - .3) * 6, 0, 1) * .8)


def stroke(field, width):  # line where field crosses 0, about `width` pixels wide
    g = np.hypot(np.gradient(field, axis=0), np.gradient(field, axis=1)) + 1e-6
    return np.clip(width / 2 + .7 - np.abs(field) / g, 0, 1)


for k in np.arange(-3, 3.2, .3):
    rgb = T.mix(rgb, T.tint((150, 112, 76), np.ones((S, S))), stroke(h - k, 3.2 if abs(k / 1.5 - round(k / 1.5)) < .01 else 1.6) * .8)
rgb = T.mix(rgb, T.tint((78, 122, 152), np.ones((S, S))), stroke(yy - .2 - .12 * np.sin(5 * xx) - .03 * np.sin(17 * xx), 8))
rgb = T.mix(rgb, T.tint((92, 84, 76), np.ones((S, S))), stroke(yy - .82 + .10 * np.sin(3.5 * xx + 1), 9))
for x, y, w, l in ((.52, .42, .05, .035), (.63, .40, .03, .05), (.44, .52, .06, .03), (.58, .55, .025, .025), (.68, .54, .05, .04)):
    rgb = T.mix(rgb, T.tint((72, 70, 68), np.ones((S, S))), ((np.abs(xx - x) < w / 2) & (np.abs(yy - y) < l / 2)).astype(float))
box = np.maximum(np.abs(xx - .56) / .19, np.abs(yy - .48) / .15) - 1
dash = (np.sin((xx + yy) * 110) > -.3).astype(float)
rgb = T.mix(rgb, T.tint((178, 48, 38), np.ones((S, S))), stroke(box, 7) * dash)
grid = np.maximum(T.line(S / 8, S / 4, .8)[None, :], T.line(S / 8, S / 4, .8)[:, None])
edge = (np.minimum(np.minimum(xx, 1 - xx), np.minimum(yy, 1 - yy)) < .025).astype(float)
fold = np.maximum(T.line(0, S / 4, 1, soft=10)[None, :], T.line(0, S / 2, 1, soft=10)[:, None]) * (1 - edge)
rgb = T.mix(rgb * (1 - .25 * grid - .12 * fold)[..., None], T.tint((226, 219, 198), np.ones((S, S))), edge)
T.save(OUT, "T_Base_Map", rgb, -2 * fold, .85, .5)
print("ok")
