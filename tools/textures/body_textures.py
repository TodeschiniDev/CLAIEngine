"""T_Hero (colour, _N, _R) from the bakes of tools/models/hero_body.py.    python tools/textures/body_textures.py <folder>"""
import sys

import numpy as np
import texlib as T
from PIL import Image, ImageDraw

OUT, S, PX = sys.argv[1], 2048, 2048 / 2.0  # pixels a metre of cloth
read = lambda n: np.asarray(Image.open(f"{OUT}/bake_{n}.png").convert("RGB").resize((S, S), Image.BICUBIC), np.float64) / 255
rng = np.random.default_rng(7)
normal, colour, ao = read("normal") * 2 - 1, read("emit") * 255, read("ao")[..., 0]
empty = colour.sum(-1) < 3
colour[empty], normal[empty], ao[empty] = (43, 43, 45), (0, 0, 1), 1
# only the folds' own shadows: the shade of one leg on the other would stay there when he walks
there = (~empty).astype(np.float64)
ao = np.where(empty, 1, np.clip(ao / np.maximum(T.blur(ao * there, 28) / np.maximum(T.blur(there, 28), .02), .05), .35, 1.15) / 1.08)

# seams: where hero_body.py laid the suit (metres from the picture's lower left corner)
draw = Image.new("L", (S, S))
pen = ImageDraw.Draw(draw)
at = lambda x, y: (x * PX, S - y * PX)
line = lambda *pts, w=2: pen.line([at(*q) for q in pts], 255, w)
MID = .01 + np.pi * .165
torso = lambda x, z: (MID + x, .02 + z - .80)
for s in (1, -1):
    line(torso(s * .006, 1.47), torso(s * .006, 1.30), torso(0, 1.293), w=2)  # the zip
    line(torso(s * .02, 1.372), torso(s * .13, 1.385), torso(s * .25, 1.40))  # the yoke, front and back
    line(torso(s * .515, 1.39), torso(s * .36, 1.40))
    line(torso(s * .265, 1.29), torso(s * .265, 1.04))  # the sides
    line(torso(s * .26, .965), torso(s * .255, .84))
    line(torso(s * .05, .972), torso(s * .085, .93), torso(s * .17, .90))  # the pockets
    line(torso(s * .33, .935), torso(s * .46, .93), torso(s * .46, .89), torso(s * .395, .875), torso(s * .33, .895), torso(s * .33, .935))
line(torso(0, .972), torso(0, .84))
line(torso(.022, .972), torso(.022, .875), torso(0, .86))
for x0 in (.01, .685):  # trousers: outer seam
    m = x0 + np.pi * .098
    line((m, .83 + .68), (m, .83 + .05))
seam = np.asarray(draw, np.float64) / 255
zip_ = Image.new("L", (S, S))
ImageDraw.Draw(zip_).line([at(*torso(0, 1.47)), at(*torso(0, 1.30))], 255, 8)
zip_ = np.asarray(zip_, np.float64) / 255

def place(x, y, w, h):  # metres -> the picture's rows and columns
    return slice(int(S - (y + h) * PX), int(S - y * PX)), slice(int(x * PX), int((x + w) * PX))


webbing, metal = place(1.41, 1.55, .57, .06), place(1.42, 1.625, .08, .07)  # strips of hero_body.py
colour[webbing], colour[metal] = (66, 63, 48), (74, 75, 77)

cloth = np.abs(colour - np.array((43, 43, 45))).sum(-1) < 9
skin = colour[..., 0] > colour[..., 2] * 1.5
hard = ~cloth & ~skin
web = (np.abs(colour - np.array((66, 63, 48))).sum(-1) < 5) & hard
yy, xx = np.mgrid[0:S, 0:S]
weave = (np.sin(xx * np.pi / 2 + yy * np.pi / 2) * .5 + (np.abs((xx % 10) - 5) > 4) + (np.abs((yy % 10) - 5) > 4)) * cloth  # ripstop, 5 mm
grain, cloud = T.noise(rng, 1.2, S), T.noise(rng, 40, S)
height = .10 * weave + .10 * grain * hard + .1 * grain * skin - 1.6 * T.blur(seam, .8) + .5 * T.blur(seam, 3) + zip_ * (np.sin(yy * np.pi / 3) * .8 + .8)
edge = np.zeros((S, S))  # the webbing: ribs along it, stitched borders
r = np.arange(S)[:, None] + 0 * xx
y0, y1 = webbing[0].start, webbing[0].stop
for e in (y0 + 14, y1 - 14):
    edge += (np.abs(r - e) < 1.6) * (xx % 7 < 4)
height += web * (.8 * np.sin(yy * np.pi / 2.5) - 1.2 * edge)
gx, gy = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) / 2, (np.roll(height, -1, 0) - np.roll(height, 1, 0)) / 2
normal = np.stack([normal[..., 0] * 1.15 - gx, normal[..., 1] * 1.15 + gy, normal[..., 2]], -1)
normal /= np.linalg.norm(normal, axis=-1, keepdims=True)

# folds read as in the drawing: ridges rubbed lighter, hollows darker (from how the bake bends)
bend = -((np.roll(normal[..., 0], -2, 1) - np.roll(normal[..., 0], 2, 1)) - (np.roll(normal[..., 1], -2, 0) - np.roll(normal[..., 1], 2, 0)))
ridge = np.clip(-T.blur(bend, 2.5) * 5, -1, 1) * np.where(cloth, 1, .45)
shade = (.55 + .45 * ao ** 1.3) * (1 + .16 * ridge) * (1 + .03 * cloud) * (1 + .02 * grain + .025 * weave) * (1 - .35 * T.blur(seam, .7))
rgb = colour * shade[..., None]
rgb *= (1 + .10 * np.sin(xx * np.pi / 2) * np.sin(yy * np.pi / 2.5) * web - .25 * edge * web)[..., None]
rgb = T.mix(rgb, T.tint((70, 71, 72), 1 + 0 * ao), zip_ * .6)
rough = np.where(cloth, .88, np.where(skin, .55, .68)) - .06 * ridge * ~cloth
for arr, suffix in ((rgb, ""), ((normal * .5 + .5) * 255, "_N"), (np.stack([rough] * 3, -1) * 255, "_R")):
    Image.fromarray(np.clip(arr, 0, 255).round().astype(np.uint8)).save(f"{OUT}/T_Hero{suffix}.png")
print("ok")
