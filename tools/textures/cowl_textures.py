"""The balaclava's own picture (cloth, seams, folds, the skull) and the eyes' strip, both taken from the owner's reference views by the place
each point of the shape has in them (tools/models/head_shape.py).    python tools/textures/cowl_textures.py <out folder>"""
import os
import sys

import numpy as np
import texlib as T
from PIL import Image, ImageFilter

sys.path.insert(0, os.path.join(T.ROOT, "tools", "models"))
import head_shape as H  # noqa: E402

OUT, S = sys.argv[1], 2048
rng = np.random.default_rng(7)
ref = Image.open(T.ROOT + "/inbox/proposta-de-personagem/balaclava.jpg").convert("RGB")

v, u = np.mgrid[0:S, 0:S]
u, v = (u + .5) / S, 1 - (v + .5) / S
a = u * 360 - 180
cowl = v > H.SPLIT
t = np.clip(1 - v / (H.SPLIT - .01), 0, 1)
py = np.where(cowl, H.cowl_py(v), H.collar_py(a, t))
dx, sp = H.ring(H.COWL, a, py)
dx2, sp2 = H.ring(H.COLLAR, a, py)
dx, sp = np.where(cowl, dx, dx2), np.where(cowl, sp, sp2)
front, x = sp < 932, np.abs(dx)


def near(p, q, path):
    """Distance in reference pixels from (p, q) to a line of points."""
    best = np.full(p.shape, 1e9)
    for (x0, y0), (x1, y1) in zip(path, path[1:]):
        k = np.clip(((p - x0) * (x1 - x0) + (q - y0) * (y1 - y0)) / ((x1 - x0) ** 2 + (y1 - y0) ** 2 + 1e-9), 0, 1)
        best = np.minimum(best, np.hypot(p - x0 - k * (x1 - x0), q - y0 - k * (y1 - y0)))
    return best


def curved(path, times=3):
    """The corners cut, over and over."""
    for _ in range(times):
        path = [path[0]] + [(p * .75 + q * .25, r * .75 + s * .25) if k == 0 else (p * .25 + q * .75, r * .25 + s * .75)
                            for (p, r), (q, s) in zip(path, path[1:]) for k in (0, 1)] + [path[-1]]
    return path


def along(path, back):
    """(dx, py) on the front or the back of the cowl -> its three coordinates."""
    out = []
    for d, p in path:
        w, f, b = (np.interp(p, H.COWL[:, 0], H.COWL[:, k]) for k in (1, 2, 3))
        e = 2.2 if back else 1.85
        z = max(0, 1 - min(1, d / w) ** e) ** (1 / e)
        out.append((d, p, 932 + z * (b - 932) if back else 932 - z * (932 - f)))
    return out


# seams: distance to the nearest one. The middle panel's runs from the brow over the crown to the nape
crown = along(curved([(12, 227), (14.5, 209.5), (25, 201), (24.5, 186), (25.2, 179)]), False) + along(curved([(28.5, 179), (30, 190), (30.5, 205), (29, 230), (25, 262)]), True)
q4 = np.stack([x[::4, ::4], py[::4, ::4], sp[::4, ::4]], -1)
best = np.full(q4.shape[:2], 1e9)
for p0, p1 in zip(crown, crown[1:]):
    p0, p1 = np.array(p0), np.array(p1)
    k = np.clip(((q4 - p0) @ (p1 - p0)) / ((p1 - p0) @ (p1 - p0) + 1e-9), 0, 1)
    best = np.minimum(best, np.linalg.norm(q4 - p0 - k[..., None] * (p1 - p0), axis=-1))
crown = np.asarray(Image.fromarray(best.astype(np.float32)).resize((S, S), Image.BICUBIC))
far = np.full((S, S), 1e9)
far = np.where(cowl, crown, far)
side = near(sp, py, curved([(895, 244), (900, 227), (901, 220), (905, 209), (915, 197), (926, 191.5), (938, 190), (953, 193), (964, 203), (969, 220), (969, 240), (966, 264)]))
far = np.where(cowl & (x > 18), np.minimum(far, side), far)
brow = near(x, py, [(26, 201), (37, 196)])
brow = np.where(cowl & front, brow, 1e9)
line = np.abs(H.away(a) - 152) * .62
line = np.minimum(line, np.abs(H.away(a) - 24) * .62)
line = np.minimum(line, np.abs(H.away(a) - 78) * .62)
far = np.where(cowl, far, line)
far = np.where(~cowl, np.minimum(far, np.abs(H.hem(a) - 4 - py) + .6), far)
far = np.where(cowl, np.minimum(far, np.abs(H.cowl_edge(a) - 3 - py) + .6), far)
groove = lambda d, w: np.clip(1 - np.abs(d) / w, 0, 1)
seam = np.maximum(groove(far, .55), np.maximum(.8 * groove(far - 2.4, .45), .7 * groove(brow, .5)))  # double, as drawn
roll = np.exp(-((far - 1.2) / 1.1) ** 2)  # the cloth swells between the two

# cloth: a fine square weave; folds, long and slanted, strong on the collar, a few at the nape
weave = .5 * np.sign(np.sin(u * 2 * np.pi * 250)) * np.sign(np.sin(v * 2 * np.pi * 250))
weave = T.blur(weave, 1)
n1, n2 = T.noise(rng, (22, 105), S), T.noise(rng, (13, 60), S)
shear = (60 * np.sin(2 * np.pi * u * 4) + 40 * n2).astype(int)
fold = np.take_along_axis(n1 + .5 * n2, (np.arange(S)[:, None] + shear) % S, 0)
fold = np.sign(fold) * np.abs(fold) ** .8
much = np.where(cowl, .10 + .5 * np.clip((py - 238) / 22, 0, 1) * np.clip((H.away(a) - 70) / 50, 0, 1), .9 * np.clip(t * 6 - .6, 0, 1) * np.clip((1.02 - t) * 6, .25, 1))
much = T.blur(much.astype(float), 10)
height = 9 * fold * much + .7 * weave + 1.3 * roll - 4 * seam
shade = 1 + .20 * fold * much + .05 * weave + .03 * roll - .68 * seam + .04 * T.noise(rng, 90, S)
rgb = T.tint((52, 53, 57), np.clip(shade, .25, 1.6))

# the skull: the owner's own drawing, at its place and size in the back view
box = (1140, 512, 1282, 684)
big = np.asarray(ref.crop(box).resize(((box[2] - box[0]) * 8, (box[3] - box[1]) * 8), Image.BICUBIC).filter(ImageFilter.GaussianBlur(3)), float).mean(-1)
white = np.clip((big - 80) / 85, 0, 1)
# its frame in that crop (x 1146..1275, y 520..680) lies on dx -27..25.5 (seen from behind), py 187.5..255.5
sx = 1146 + (-dx + 27) / 52.5 * 129
sy = 520 + (py - 187.5) / 68 * 160
ix, iy = ((sx - box[0]) * 8).astype(int), ((sy - box[1]) * 8).astype(int)
inside = cowl & ~front & (sx > 1142) & (sx < 1279) & (sy > 515) & (sy < 682)
skull = np.where(inside, white[np.clip(iy, 0, white.shape[0] - 1), np.clip(ix, 0, white.shape[1] - 1)], 0)
rgb = T.mix(rgb, T.tint((152, 151, 144), 1 + .06 * weave + .04 * T.noise(rng, 60, S)), .92 * skull * (1 - .5 * seam))
T.save(OUT, "T_Gear_Cowl", rgb, height + .8 * skull, np.clip(.86 + .03 * weave - .05 * skull + .05 * seam, 0, 1), .55)

# the strip of face between hood and mask: the front view's, its drawn border grown over
x0, y0, x1, y1 = H.MID - 44, 218, H.MID + 44, 264
face = np.asarray(ref.crop((x0, y0, x1, y1)).resize((1024, 535), Image.LANCZOS), float)
k = 1024 / (x1 - x0)
yy, xx = np.mgrid[0:535, 0:1024]
px, qy = xx / k + x0 - H.MID, yy / k + y0
low = np.interp(np.abs(px), [0, 5, 10, 15, 20, 25, 30, 34], [247.6, 248.8, 252.4, 255, 255.8, 255, 252.5, 248])
ok = ((qy > 229.2 + .45 * np.clip(np.abs(px) - 24, 0, 99)) & (qy < low - 2.0) & (np.abs(px) < 35.2) & (np.abs(px) < 35.5 - .35 * np.abs(qy - 240) ** 1.0 * .6)).astype(float)
pad = lambda im, g: np.asarray(T.blur(np.pad(im, ((200, 200), (200, 200)) + ((0, 0),) * (im.ndim - 2)), g))[200:-200, 200:-200]
fill, left = face * ok[..., None], ok
for g in (4, 10, 25, 60, 120):
    w = pad(ok, g)
    grown = pad(face * ok[..., None], g) / (w[..., None] + 1e-4)
    use = (left < .5) & (w > .03)
    fill[use], left = grown[use], np.where(use, 1, left)
fill[left < .5] = (150, 105, 80)
T.save(OUT, "T_Gear_Face", fill * .9, np.zeros((535, 1024)), .62, 1)
print("ok")
