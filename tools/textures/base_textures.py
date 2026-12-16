"""REQ-05: the 5 textures shared by the base pieces, from CC0 photos already in inbox/REQ-01 and REQ-02.
Usage: python tools/textures/base_textures.py [out folder]   Default out: inbox/REQ-05. Prints "ok".
T_Base_Concrete 2 m, T_Base_Metal 2 m, T_Base_Steel 1 m, T_Base_Wood 1 m (grain along u), T_Base_Canvas 1 m."""
import sys

import numpy as np
import texlib as T

OUT = sys.argv[1] if len(sys.argv) > 1 else T.ROOT + "/inbox/REQ-05"
rng = np.random.default_rng(5)
S = 1024

# light precast concrete: photo + soft vertical rain streaks + a few air bubbles
d = T.detail("Concrete032", fine=1.2)
streak = T.noise(rng, (220, 9)) * 0.5 + T.noise(rng, (120, 30)) * 0.5
pores = np.clip(T.noise(rng, 2.2) - 2.9, 0, 1)
shade = 1 + 0.05 * d + 0.03 * streak - 0.25 * pores
T.save(OUT, "T_Base_Concrete", T.tint((176, 174, 166), shade), 0.8 * d - 4 * pores, 0.82 + 0.04 * d, 0.5)


def paint(colour, name, wear, tile_detail=1.0):
    """Painted metal: even colour, scratches and chips of PaintedMetal004 kept at `wear`."""
    c = T.photo("PaintedMetal004")
    sat = (c.max(-1) - c.min(-1)) / (c.max(-1) + 0.01)
    bare = T.blur(np.clip((0.45 - sat) / 0.25, 0, 1), 1.2)
    dust = T.noise(rng, 140)
    rgb = T.mix(T.tint(colour, 1 + 0.03 * dust + 0.02 * T.noise(rng, 25)), T.tint((122, 124, 122), 1 + 0.04 * dust), bare * wear)
    T.save(OUT, name, rgb, -1.2 * bare * wear + 0.3 * T.noise(rng, 30), 0.52 - 0.12 * bare * wear + 0.04 * dust, 0.8)


paint((126, 136, 121), "T_Base_Metal", 0.35)

# bare galvanized steel
d = T.detail("Metal016", fine=1.5)
T.save(OUT, "T_Base_Steel", T.tint((156, 160, 159), 1 + 0.05 * d), 0.4 * d, 0.42 + 0.05 * d, 0.5)

# used wood: the photo's grain, turned along u, greyed by the weather, with darker cracks
c = T.photo("Wood092", turn=1)
d = T.unit(T.blur(c.mean(-1), (0.8, 2)) - 0.6 * T.blur(c.mean(-1), 120))
crack = np.clip(T.noise(rng, (1.6, 70)) - 2.0, 0, 1)
grey = np.clip(0.5 + 0.25 * T.noise(rng, (40, 200)), 0, 1)
rgb = T.mix(T.tint((150, 124, 95), 1 + 0.10 * d), T.tint((145, 137, 123), 1 + 0.08 * d), grey) * (1 - 0.45 * crack)[..., None]
T.save(OUT, "T_Base_Wood", rgb, 0.8 * d - 3 * crack, 0.8 + 0.03 * d, 0.6)

# canvas (sandbags, tarps): soft folds and a coarse weave, weak enough not to shimmer
yy, xx = np.mgrid[0:S, 0:S] * 2 * np.pi / S
weave = np.sin(xx * 128) * 0.5 + np.sin(yy * 128) * 0.5
fold = 0.6 * T.noise(rng, 60) + 0.4 * T.noise(rng, 18)
stain = T.noise(rng, 130)
T.save(OUT, "T_Base_Canvas", T.tint((156, 145, 114), 1 + 0.05 * fold + 0.03 * stain + 0.015 * weave), 1.6 * fold + 0.5 * weave,
       0.92 + 0.02 * stain, 0.6)
print("ok")
