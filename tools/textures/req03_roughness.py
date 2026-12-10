"""REQ-03: roughness maps (_R) of the REQ-01 street textures, from the ambientCG Roughness maps of the same sources,
cut and tiled exactly like the colour (tools/textures/req01_streets.py) and moved to the averages the engine asked for.
Usage: python tools/textures/req03_roughness.py [out folder]   Default out: inbox/REQ-03. Prints each file and its mean."""
import os
import sys
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, "inbox", "REQ-01", "fonte")
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "inbox", "REQ-03")
os.makedirs(OUT, exist_ok=True)
S = 1024


def load(asset, kind, mode="L"):
    return np.asarray(Image.open(f"{SRC}/{asset}/{asset}_2K-JPG_{kind}.jpg").convert(mode), np.float32) / 255


def resize(a, w, h):
    return np.asarray(Image.fromarray(a).resize((w, h), Image.LANCZOS), np.float32)


def blur_wrap(a, px):
    f = np.fft.fft2(a)
    fy, fx = np.fft.fftfreq(a.shape[0])[:, None], np.fft.fftfreq(a.shape[1])[None, :]
    return np.real(np.fft.ifft2(f * np.exp(-2 * (np.pi * px) ** 2 * (fx * fx + fy * fy))))


def calm(a, px=1.5, keep=0.5):
    """No fine variation that shimmers far away (same rule as the colour)."""
    low = blur_wrap(a, px)
    return low + keep * (a - low)


def fit(r, mean, spread, lo=0.0):
    """Mean = asked value; variation scaled to `spread` (std), never below lo."""
    r = (r - r.mean()) / (r.std() + 1e-6) * spread
    r = np.clip(mean + r, lo, 1)
    return np.clip(r + (mean - r.mean()), lo, 1)


def save(r, name):
    Image.fromarray((np.clip(r, 0, 1) * 255).round().astype(np.uint8), "L").save(f"{OUT}/{name}_R.png", optimize=True)
    print(f"{name}_R: media {r.mean():.3f}")


# asphalt: photo roughness + darker spots (stains, patches, worn paths) smoother, down to ~0.6
for asset, name in (("Road013A", "T_Road_Asphalt_A"), ("Road013C", "T_Road_Asphalt_B")):
    r = calm(resize(load(asset, "Roughness"), S, S))
    lum = calm(resize(load(asset, "Color"), S, S), 3)
    dark = np.clip((lum.mean() - lum) / (lum.std() + 1e-6), 0, 3)  # how much darker than usual
    r = fit(r, 0.8, 0.035) - 0.06 * dark
    save(fit(r, 0.8, 0.05, 0.58), name)

# dirt: almost no shine
r = calm(resize(np.tile(load("Ground103", "Roughness"), (2, 2)), S, S))
save(fit(r, 0.95, 0.02, 0.88), "T_Road_Dirt")

# concrete slabs: 0.8, joints (drawn at 0.5 m and 1.5 m in the colour) fully rough
r = fit(calm(resize(load("Concrete032", "Roughness"), S, S)), 0.8, 0.03)
P = S // 2
dd = np.abs(((np.arange(S) - P // 2) % P) - P / 2)
edge = np.minimum((P / 2 - dd)[:, None], (P / 2 - dd)[None, :])
joint = np.clip(1 - (edge - 3) / 2, 0, 1)
save(r * (1 - joint) + 0.95 * joint, "T_Sidewalk_Concrete")

# interlocking blocks: block tops 0.75, joints (low in the height map) 0.95
r = fit(calm(resize(load("PavingStones099", "Roughness"), S, S)), 0.75, 0.025)
h = resize(load("PavingStones099", "Displacement"), S, S)
joint = np.clip((np.percentile(h, 12) - h) / 0.05 + 0.5, 0, 1)
joint = blur_wrap(joint, 0.8)
r = r * (1 - joint) + 0.95 * joint
save(r, "T_Sidewalk_Blocks")
print(f"  bloquinhos sem as juntas: {(r[joint < 0.1]).mean():.3f}; juntas: {joint.mean() * 100:.0f}% da imagem")

# curb: same strips as the colour (top face above, vertical face below), 0.75, worn edge in the middle 0.65
W, H = 1024, 512
src = load("Concrete032", "Roughness")


def strip1m(a, y0):
    w = (0.5 + 0.5 * np.sin(np.pi * np.arange(1024) / 1024))[None, :]
    s = a[y0:y0 + 154]
    return resize(s[:, :1024] * w + s[:, 1024:] * (1 - w), W, H // 2)


r = fit(calm(np.concatenate([strip1m(src, 200), strip1m(src, 900)], 0)), 0.76, 0.025)
yy = np.arange(H)[:, None]
arris = np.exp(-((yy - H / 2) / 7) ** 2) * np.ones((1, W))
jd = np.abs(np.arange(W) - W / 2)[None, :]
joint = np.clip(1 - (jd - 5) / 2, 0, 1) * np.ones((H, 1))
r = r * (1 - arris) + 0.65 * arris
save(r * (1 - joint) + 0.95 * joint, "T_Curb")
