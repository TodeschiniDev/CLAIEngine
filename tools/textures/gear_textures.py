"""The character's gear (docs/decisoes/personagem.md): polymer, metal, webbing, dark rubber. Made here, no photos. 25 cm a repetition
(webbing 10 cm).    python tools/textures/gear_textures.py <out folder>"""
import sys

import numpy as np
import texlib as T
from PIL import Image, ImageDraw

OUT, S = sys.argv[1], 512
rng = np.random.default_rng(19)


def scratches(many, long):
    """0..1: thin marks in every direction, wrapped."""
    a = np.zeros((S, S))
    for _ in range(many):
        x, y, t, n = rng.random() * S, rng.random() * S, rng.random() * np.pi, int(long * (0.3 + rng.random()))
        k = np.arange(n)
        a[(y + k * np.sin(t)).astype(int) % S, (x + k * np.cos(t)).astype(int) % S] = 0.3 + 0.7 * rng.random()
    return np.clip(T.blur(a, 0.6) * 1.6, 0, 1)


def hard(name, colour, worn, rough, marks):
    grain, cloud, s = T.noise(rng, 0.9, S), T.noise(rng, 60, S), scratches(marks, 70)
    rgb = T.mix(T.tint(colour, 1 + 0.025 * grain + 0.05 * cloud), T.tint(worn, 1 + 0.03 * grain), 0.6 * s)
    T.save(OUT, name, rgb, 0.25 * grain - 0.8 * s, np.clip(rough + 0.03 * cloud - 0.12 * s, 0.2, 0.95), 0.6)


hard("T_Gear_Polymer", (54, 55, 58), (78, 80, 83), 0.6, 24)  # 3A3F45, less blue: under the sky it turned blue
hard("T_Gear_Plate", (88, 89, 91), (118, 120, 122), 0.5, 30)
hard("T_Gear_Edge", (126, 128, 131), (150, 152, 154), 0.45, 16)  # the rubbed corners of the plates
hard("T_Gear_Metal", (90, 98, 106), (138, 145, 150), 0.44, 90)  # 5A626A
hard("T_Gear_Rubber", (34, 35, 37), (48, 49, 50), 0.82, 8)
yy, xx = np.mgrid[0:S, 0:S] * 2 * np.pi / S
# pierced metal: round holes in staggered rows (2 cm a repetition)
hole = np.maximum(np.cos(xx * 5) + np.cos(yy * 5), np.cos(xx * 5 + np.pi) + np.cos(yy * 5 + np.pi))
hole = np.clip((hole - 1.15) * 4, 0, 1)
T.save(OUT, "T_Gear_Grille", T.mix(T.tint((74, 76, 80), 1 + 0 * xx), T.tint((14, 14, 15), 1 + 0 * xx), hole), -4 * hole, 0.5 + 0.4 * hole, 0.6)
weave = np.sin(yy * 32) * np.sign(np.sin(xx * 16)) * 0.6 + 0.4 * np.abs(np.sin(xx * 16))
T.save(OUT, "T_Gear_Webbing", T.tint((78, 75, 57), 1 + 0.07 * weave + 0.05 * T.noise(rng, 50, S)), 1.5 * weave, 0.9 + 0.02 * weave, 0.5)

# dark technical cloth (cowl, clothes); the same with a worn skull painted on (back of the head, 9 x 10 cm)
twill = np.sin((xx + yy) * 32) * 0.6 + 0.4 * np.sin((xx - yy) * 64)
fold = T.noise(rng, 45, S)
cloth, bump = T.tint((41, 43, 46), 1 + 0.06 * twill + 0.015 * fold), 0.9 * twill
T.save(OUT, "T_Gear_Cloth", cloth, bump, 0.88 + 0.02 * twill, 0.5)
im = Image.new("L", (S, S), 0)
d = ImageDraw.Draw(im)
at = lambda pts: [(x * S, y * S) for x, y in pts]
d.ellipse(at([(.16, .06), (.84, .68)]), fill=255)
d.polygon(at([(.17, .40), (.83, .40), (.80, .60), (.70, .68), (.68, .84), (.60, .92), (.40, .92), (.32, .84), (.30, .68), (.20, .60)]), fill=255)
for s in (-1, 1):
    m = lambda pts: at([(.5 + s * x, y) for x, y in pts])
    d.polygon(m([(.07, .50), (.13, .43), (.26, .42), (.29, .50), (.24, .59), (.12, .59)]), fill=0)  # eye
    d.polygon(m([(.00, .57), (.05, .67), (.02, .70), (.00, .67)]), fill=0)  # nose
    d.polygon(m([(.31, .60), (.22, .68), (.22, .80), (.33, .84)]), fill=0)  # under the cheek
    for x in (.035, .10):
        d.line(m([(x, .77), (x, .92)]), fill=0, width=S // 60)
d.line(at([(.30, .77), (.70, .77)]), fill=0, width=S // 70)
d.line(at([(.56, .06), (.53, .16), (.57, .24), (.54, .33)]), fill=0, width=S // 80)  # the crack
worn = np.clip(1.4 + 0.5 * T.noise(rng, 2.5, S) + 0.6 * T.noise(rng, 14, S), 0, 1)
paint = np.clip(T.blur(np.asarray(im, np.float64) / 255, 1.2), 0, 1) * worn
T.save(OUT, "T_Gear_Skull", T.mix(cloth, T.tint((138, 136, 128), 1 + 0.06 * fold + 0.04 * twill), 0.85 * paint), bump + 0.8 * paint, 0.86 - 0.06 * paint, 0.5)
print("ok")
