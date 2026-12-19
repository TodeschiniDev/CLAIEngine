"""The character's gear (docs/decisoes/personagem.md): polymer, metal, webbing, dark rubber. Made here, no photos. 25 cm a repetition
(webbing 10 cm).    python tools/textures/gear_textures.py <out folder>"""
import sys

import numpy as np
import texlib as T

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


hard("T_Gear_Polymer", (58, 63, 69), (92, 98, 104), 0.62, 40)  # 3A3F45
hard("T_Gear_Metal", (90, 98, 106), (138, 145, 150), 0.44, 90)  # 5A626A
hard("T_Gear_Rubber", (34, 35, 37), (48, 49, 50), 0.82, 8)
yy, xx = np.mgrid[0:S, 0:S] * 2 * np.pi / S
weave = np.sin(yy * 32) * np.sign(np.sin(xx * 16)) * 0.6 + 0.4 * np.abs(np.sin(xx * 16))
T.save(OUT, "T_Gear_Webbing", T.tint((84, 82, 58), 1 + 0.07 * weave + 0.05 * T.noise(rng, 50, S)), 1.5 * weave, 0.9 + 0.02 * weave, 0.5)
print("ok")
