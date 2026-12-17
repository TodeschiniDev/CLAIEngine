"""REQ-09: T_Base_Signs, one atlas for every hazard symbol and stripe. No words: symbols only, drawn here.
python tools/textures/signs_texture.py [out]   Default: inbox/REQ-09. Prints "ok".
Layout (pixels from the top-left; uv v = 1 - y/1024), see CELLS: row 0 = the four signs, 256 px each;
row 1 = sign back, yellow paint, black paint, amber lens; lower half = yellow/black stripes, 512 px per metre, tiling in u."""
import sys

import numpy as np
from PIL import Image, ImageDraw

import texlib as T

OUT = sys.argv[1] if len(sys.argv) > 1 else T.ROOT + "/inbox/REQ-09"
CELLS = {"Shock": (0, 0), "Danger": (1, 0), "Flammable": (2, 0), "NoEntry": (3, 0),
         "Back": (0, 1), "Yellow": (1, 1), "Black": (2, 1), "Lens": (3, 1)}
S, C, K = 1024, 256, 4  # image, cell, supersampling
YEL, BLK, RED, WHT, GRY = (222, 178, 38), (28, 28, 28), (186, 42, 34), (226, 224, 214), (128, 134, 126)
rng = np.random.default_rng(9)


def cell_image(draw_fn):
    im = Image.new("RGB", (C * K, C * K), WHT)
    d = ImageDraw.Draw(im)
    draw_fn(d, lambda pts: [(x * C * K, y * C * K) for x, y in pts], C * K)
    return np.asarray(im.resize((C, C), Image.LANCZOS), np.float64)


def triangle(d, P, s, symbol):
    d.polygon(P([(.5, .08), (.94, .86), (.06, .86)]), fill=BLK)
    d.polygon(P([(.5, .19), (.845, .80), (.155, .80)]), fill=YEL)
    symbol(d, P, s)


def bolt(d, P, s):
    d.polygon(P([(.53, .32), (.40, .56), (.50, .56), (.44, .76), (.62, .49), (.52, .49), (.60, .32)]), fill=BLK)


def bang(d, P, s):
    d.polygon(P([(.46, .34), (.54, .34), (.525, .62), (.475, .62)]), fill=BLK)
    d.ellipse(P([(.455, .66), (.545, .75)]), fill=BLK)


def flame(d, P, s):
    d.polygon(P([(.50, .30), (.60, .45), (.63, .58), (.60, .68), (.53, .74), (.47, .74), (.38, .68), (.36, .58), (.41, .49),
                 (.45, .57), (.47, .45)]), fill=BLK)
    d.polygon(P([(.51, .52), (.56, .62), (.54, .70), (.46, .70), (.45, .63)]), fill=YEL)
    d.rectangle(P([(.33, .755), (.67, .775)]), fill=BLK)


def no_entry(d, P, s):
    d.ellipse(P([(.10, .10), (.90, .90)]), fill=RED)
    d.ellipse(P([(.19, .19), (.81, .81)]), fill=WHT)
    w = .055 * s  # walking person
    d.ellipse(P([(.47, .25), (.57, .35)]), fill=BLK)
    for a, b in (((.50, .38), (.48, .56)), ((.48, .56), (.40, .72)), ((.48, .56), (.57, .64)), ((.57, .64), (.58, .75)),
                 ((.50, .40), (.40, .50)), ((.50, .40), (.60, .48))):
        d.line(P([a, b]), fill=BLK, width=int(w))
    d.line(P([(.24, .24), (.76, .76)]), fill=RED, width=int(.10 * s))


def screws(d, P, s):
    for x in (.07, .93):
        for y in (.07, .93):
            d.ellipse(P([(x - .028, y - .028), (x + .028, y + .028)]), fill=(150, 152, 148))
            d.line(P([(x - .018, y), (x + .018, y)]), fill=(90, 92, 90), width=int(.008 * s))


def sign(symbol, triangle_sign=True):
    def draw(d, P, s):
        d.rectangle(P([(0, 0), (1, 1)]), fill=WHT if not triangle_sign else (232, 228, 214))
        d.rectangle(P([(0, 0), (1, 1)]), outline=(150, 150, 140), width=int(.012 * s))
        triangle(d, P, s, symbol) if triangle_sign else symbol(d, P, s)
        screws(d, P, s)
    return cell_image(draw)


def flat(colour):
    return np.ones((C, C, 3)) * np.asarray(colour, np.float64)


img = np.zeros((S, S, 3))
cells = {"Shock": sign(bolt), "Danger": sign(bang), "Flammable": sign(flame), "NoEntry": sign(no_entry, False),
         "Back": flat(GRY), "Yellow": flat(YEL), "Black": flat((40, 40, 38)), "Lens": flat((206, 132, 34))}
for name, (cx, cy) in CELLS.items():
    img[cy * C:(cy + 1) * C, cx * C:(cx + 1) * C] = cells[name]
yy, xx = np.mgrid[0:S // 2, 0:S]
img[S // 2:] = np.where((((xx + yy) // 128) % 2 == 0)[..., None], np.asarray(YEL, float), np.asarray(BLK, float) + 12)

# wear: faded paint and scratches from the CC0 painted metal photo, weak enough to keep the symbols readable at 20 m
c = T.photo("PaintedMetal004")
sat = (c.max(-1) - c.min(-1)) / (c.max(-1) + .01)
bare = T.blur(np.clip((.45 - sat) / .25, 0, 1), 1.0) * .45
fade = .10 * np.clip(T.noise(rng, 90), -1, 1)
img = T.mix(img * (1 - fade)[..., None] + 255 * .05 * fade[..., None], np.full((S, S, 3), 140.0), bare)
height = -1.5 * bare
for name in ("Shock", "Danger", "Flammable", "NoEntry"):  # screw heads stand out
    cx, cy = CELLS[name]
    for x in (.07, .93):
        for y in (.07, .93):
            py, px = np.mgrid[0:C, 0:C] / C
            dome = np.clip(1 - np.hypot(px - x, py - y) / .028, 0, 1)
            height[cy * C:(cy + 1) * C, cx * C:(cx + 1) * C] += 6 * dome
rough = .55 - .15 * bare
rough[256:512, 768:1024] = .25  # lens
T.save(OUT, "T_Base_Signs", img, height, rough, .8)
print("ok")
