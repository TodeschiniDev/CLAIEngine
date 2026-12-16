"""REQ-08: the 5 textures of the valley and the yard. python tools/textures/nature_textures.py [out]   Default: inbox/REQ-08.
T_Nature_Needles, T_Nature_Bark, T_Nature_Rock 1 m; T_Base_Container, T_Base_Tarp 2 m. All tile. Prints "ok"."""
import sys

import numpy as np
import texlib as T

OUT = sys.argv[1] if len(sys.argv) > 1 else T.ROOT + "/inbox/REQ-08"
rng = np.random.default_rng(8)
S = 1024
ONE = np.ones((S, S))

# pine crown: drooping tufts, nearly vertical strokes; contrast only at sizes that survive from afar.
# Covers 2.2 m x 1 m. Two hues in one image: cold green around u = 0.25, warmer around u = 0.75, so the trees differ.
tuft = .55 * T.noise(rng, (34, 6)) + .45 * T.noise(rng, (15, 3))
mass = T.noise(rng, (48, 22))
warm = np.broadcast_to(T.blur(np.broadcast_to((np.arange(S) >= S / 2).astype(float), (S, S)).copy(), (.01, 20)), (S, S))
rgb = T.mix(T.tint((56, 74, 62), 1 + .12 * tuft + .05 * mass), T.tint((80, 88, 58), 1 + .12 * tuft + .05 * mass), warm)
rgb = T.mix(rgb, T.tint((36, 44, 37), ONE), np.clip(-tuft * .7 - .35, 0, 1) * .75)
T.save(OUT, "T_Nature_Needles", rgb, 3 * tuft + 2 * mass, .85 + .02 * tuft, .7)

# bark: long vertical plates with dark cracks
plate = .6 * T.noise(rng, (70, 11)) + .4 * T.noise(rng, (26, 6))
crack = np.clip(-plate * .7 - .35, 0, 1)
rgb = T.tint((106, 95, 84), 1 + .10 * plate + .03 * T.noise(rng, 80)) * (1 - .38 * crack)[..., None]
T.save(OUT, "T_Nature_Bark", rgb, 5 * np.clip(plate, -1.4, 1.2), .9 - .03 * plate, .8)

# rock: grey, soft strata, a little moss in wide patches
d = T.detail("Concrete032", fine=1.2)
lump = .5 * T.noise(rng, (26, 60)) + .5 * T.noise(rng, 20)
moss = np.clip(T.noise(rng, 40) * .5 + .35 * lump - .45, 0, 1)
rgb = T.mix(T.tint((128, 128, 123), 1 + .05 * d + .06 * lump), T.tint((92, 102, 70), 1 + .08 * lump), T.blur(moss, 2) * .6)
T.save(OUT, "T_Nature_Rock", rgb, 4 * lump + 1.2 * d, .86 + .03 * d, .8)

# cargo container: trapezoid ribs every 0.25 m, muted paint, rust along a few ribs; nothing written
u = np.arange(S) / S * 2
saw = np.abs(((u / .25) % 1) - .5) * 4 - 1  # triangle wave -1..1
rib = T.blur(np.broadcast_to(np.clip(saw * 2.2, -1, 1), (S, S)).copy(), (0.01, 2.5))
cloud = T.noise(rng, 130)
c = T.photo("PaintedMetal004")
sat = (c.max(-1) - c.min(-1)) / (c.max(-1) + .01)
bare = T.blur(np.clip((.45 - sat) / .25, 0, 1), 1.5)
rust = np.clip(T.noise(rng, (60, 14)) - 1.8, 0, 1) * .45 + bare * .12
rgb = T.mix(T.tint((108, 122, 130), 1 + .03 * cloud + .05 * rib), T.tint((128, 92, 70), 1 + .06 * cloud), rust)
T.save(OUT, "T_Base_Container", rgb, 9 * rib - rust, .55 + .25 * rust, .8)

# tarp: thick olive canvas with soft folds, for tent and net
fold = .5 * T.noise(rng, (120, 30)) + .5 * T.noise(rng, 45)
patch = T.blur((T.noise(rng, 60) > .35).astype(float), 4)
rgb = T.mix(T.tint((112, 116, 88), 1 + .05 * fold), T.tint((92, 98, 76), 1 + .05 * fold), patch * .6)
T.save(OUT, "T_Base_Tarp", rgb, 5 * fold, .93 + .01 * fold, .7)
print("ok")
