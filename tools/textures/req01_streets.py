"""REQ-01: street textures from ambientCG photo materials (CC0), fitted to the engine's sizes and colours.
Usage: python tools/textures/fetch_ambientcg.py, then python tools/textures/req01_streets.py [out folder]
Default out: inbox/REQ-01. Prints "ok"."""
import sys, os
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DL = os.path.join(ROOT, "inbox", "REQ-01", "fonte")
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "inbox", "REQ-01")
os.makedirs(OUT, exist_ok=True)
RNG = np.random.default_rng(10122026)


def load(asset, kind):
    return np.asarray(Image.open(f"{DL}/{asset}/{asset}_2K-JPG_{kind}.jpg").convert("RGB"), np.float32)


def resize(a, w, h):
    return np.stack([np.asarray(Image.fromarray(a[..., c]).resize((w, h), Image.LANCZOS)) for c in range(a.shape[2])], -1)


def blur_wrap(a, px):
    f = np.fft.fft2(a, axes=(0, 1))
    fy = np.fft.fftfreq(a.shape[0])[:, None]
    fx = np.fft.fftfreq(a.shape[1])[None, :]
    g = np.exp(-2 * (np.pi * px) ** 2 * (fx * fx + fy * fy))
    if a.ndim == 3:
        g = g[..., None]
    return np.real(np.fft.ifft2(f * g, axes=(0, 1)))


def noise(h, w, size_px):
    f = np.fft.fft2(RNG.standard_normal((h, w)))
    fy = np.fft.fftfreq(h)[:, None]
    fx = np.fft.fftfreq(w)[None, :]
    f *= np.exp(-(fx * fx + fy * fy) * (size_px * np.pi / 2) ** 2)
    n = np.real(np.fft.ifft2(f))
    return (n - n.mean()) / n.std()


def calm(a, fine_px=1.2, keep=0.6, flat_px=120, flat=0.7):
    """Soften the finest grain (what shimmers far away), keep the shapes, and take out most of the
    big light/dark clouds of the photo (they make the repetition visible)."""
    low = blur_wrap(a, fine_px)
    a = low + keep * (a - low)
    big = blur_wrap(a, flat_px)
    return a - flat * (big - big.reshape(-1, a.shape[-1]).mean(0))


def fit_colour(a, target, contrast=1.0, keep_hue=0.5):
    """Mean colour = target. Detail kept from luminance (and some of the original hue variation)."""
    lum = a @ np.array([0.299, 0.587, 0.114], np.float32)
    rel = (lum - lum.mean()) / lum.mean() * contrast
    t = np.asarray(target, np.float32)
    out = t[None, None, :] * (1 + rel[..., None])
    hue = a / (lum[..., None] + 1e-3) - (a / (lum[..., None] + 1e-3)).reshape(-1, 3).mean(0)
    out *= 1 + keep_hue * hue
    out *= t / out.reshape(-1, 3).mean(0)
    return np.clip(out, 0, 255)


def save_rgb(a, name):
    Image.fromarray(np.clip(a, 0, 255).round().astype(np.uint8), "RGB").save(f"{OUT}/{name}.png", optimize=True)


def normal_from(a):  # 0..255 GL normal -> unit vectors
    n = a / 127.5 - 1
    return n / np.linalg.norm(n, axis=-1, keepdims=True)


def save_normal(n, name, extra_h=None, strength=3.0):
    if extra_h is not None:
        gx = (np.roll(extra_h, -1, 1) - np.roll(extra_h, 1, 1)) * 0.5 * strength
        gy = (np.roll(extra_h, -1, 0) - np.roll(extra_h, 1, 0)) * 0.5 * strength
        n = n + np.stack([-gx, gy, np.zeros_like(gx)], -1)
        n /= np.linalg.norm(n, axis=-1, keepdims=True)
    Image.fromarray(((n * 0.5 + 0.5) * 255).round().astype(np.uint8), "RGB").save(f"{OUT}/{name}_N.png", optimize=True)


S = 1024
ASPHALT = (77, 77, 82)      # engine ROAD_STREET 0.30 0.30 0.32
DIRT = (115, 92, 64)        # engine ROAD_DIRT 0.45 0.36 0.25
CONCRETE = (153, 153, 145)  # engine sidewalk CONCRETE 0.60 0.60 0.57

# ---- 1, 2 asphalt: the whole 2K image = 4 x 4 m. Both from the same base, same colour fit, so they blend.
for src, name in (("Road013A", "T_Road_Asphalt_A"), ("Road013C", "T_Road_Asphalt_B")):
    c = calm(resize(load(src, "Color"), S, S), flat_px=40, flat=0.6)
    save_rgb(fit_colour(c, ASPHALT, contrast=1.15, keep_hue=0.3), name)
    save_normal(normal_from(resize(load(src, "NormalGL"), S, S)), name)

# ---- 3 dirt: the photo covers about 2 m, so 2 x 2 copies = 4 x 4 m; light tyre ruts along the road (vertical).
c = load("Ground103", "Color")
lum = c.mean(-1, keepdims=True)
green = np.clip((c[..., 1:2] - c[..., 0:1]) / 30, 0, 1)  # tame the moss specks
c = c * (1 - 0.7 * green) + lum * np.array([1.08, 0.95, 0.75]) * 0.7 * green
c = calm(resize(np.tile(c, (2, 2, 1)), S, S), 1.0, 0.7)
y = np.arange(S)[:, None] / S
rut = np.zeros((S, S), np.float32)
for x0 in (0.22, 0.52):
    cx = (x0 + 0.012 * np.sin(2 * np.pi * (y + x0)) + 0.006 * np.sin(6 * np.pi * y)) * S
    d = np.abs((np.arange(S)[None, :] - cx + S / 2) % S - S / 2)
    rut += np.exp(-(d / 28) ** 2) * (0.7 + 0.3 * noise(S, S, 60))
rut = np.clip(rut, 0, 1)
c = c * (1 - 0.06 * rut[..., None])
c = c * (1 - rut[..., None] * 0.25) + blur_wrap(c, 2.5) * rut[..., None] * 0.25  # packed: less loose grit
save_rgb(fit_colour(c, DIRT, contrast=1.0, keep_hue=0.8), "T_Road_Dirt")
save_normal(normal_from(resize(np.tile(load("Ground103", "NormalGL"), (2, 2, 1)), S, S)), "T_Road_Dirt", -rut, 2.0)

# ---- 4 concrete slabs: the photo = 2 x 2 m; joints drawn at 0.5 m and 1.5 m (inside the image).
c = calm(resize(load("Concrete032", "Color"), S, S))
P = S // 2
dd = np.abs(((np.arange(S) - P // 2) % P) - P / 2)
edge = np.minimum((P / 2 - dd)[:, None], (P / 2 - dd)[None, :])  # px to nearest joint
joint = np.clip(1 - (edge - 3) / 2, 0, 1)
edge_dirt = np.exp(-edge / 16) * np.clip(0.7 + 0.3 * noise(S, S, 25), 0, 1.3)
ix = ((np.arange(S) - P // 2) % S) // P
tone = 1 + RNG.normal(0, 0.03, 4)[(ix[:, None] * 2 + ix[None, :])]
c = c * tone[..., None]
c = c * (1 - 0.5 * joint[..., None]) * (1 - 0.08 * edge_dirt[..., None])
save_rgb(fit_colour(c, CONCRETE, contrast=1.0, keep_hue=0.3), "T_Sidewalk_Concrete")
save_normal(normal_from(resize(load("Concrete032", "NormalGL"), S, S)), "T_Sidewalk_Concrete", -joint * 2, 2.0)

# ---- 5 interlocking blocks: the photo is about 2.2 m; used whole as 2 x 2 m (blocks ~18 cm).
c = calm(resize(load("PavingStones099", "Color"), S, S), 0.8, 0.7)
save_rgb(fit_colour(c, CONCRETE, contrast=1.1, keep_hue=0.5), "T_Sidewalk_Blocks")
save_normal(normal_from(resize(load("PavingStones099", "NormalGL"), S, S)), "T_Sidewalk_Blocks")

# ---- 6 curb: 1 m x 0.30 m in 1024 x 512. Top half = top face, bottom half = vertical face.
# Concrete032 is 2 m wide: 1 m = 1024 px of the 2K image; 0.15 m = 154 px per face.
W, H = 1024, 512
src = load("Concrete032", "Color")

def strip1m(a, y0):
    """1 m strip that wraps: the 2 m photo folded in half, cross-faded so x=0 and x=1 m match."""
    w = (0.5 + 0.5 * np.sin(np.pi * np.arange(1024) / 1024))[None, :, None]
    s = a[y0:y0 + 154]
    return resize(s[:, :1024] * w + s[:, 1024:] * (1 - w), W, H // 2)


top = strip1m(src, 200)
face = strip1m(src, 900)
c = np.concatenate([top * 1.04, face * 0.94], 0)
yy = np.arange(H)[:, None]
xx = np.arange(W)[None, :]
arris = np.exp(-((yy - H / 2) / 7) ** 2) * (0.6 + 0.4 * np.clip(noise(H, W, 40), -1, 1))
c = c * (1 + 0.10 * arris[..., None])
grime = (np.clip((yy - H * 0.62) / (H * 0.38), 0, 1) ** 1.5) * np.clip(0.8 + 0.3 * noise(H, W, 50), 0, 1.5)
c = c * (1 - 0.25 * grime[..., None])
jd = np.abs(((xx - W / 2 + W / 2) % W) - W / 2)
joint = np.clip(1 - (jd - 5) / 2, 0, 1) * np.ones((H, 1))
c = c * (1 - 0.5 * joint[..., None])
save_rgb(fit_colour(calm(c), (160, 159, 152), contrast=1.0, keep_hue=0.3), "T_Curb")
ns = load("Concrete032", "NormalGL")
nrm = np.concatenate([strip1m(ns, 200), strip1m(ns, 900)], 0)
save_normal(normal_from(nrm), "T_Curb", -2 * joint + arris, 2.0)

# ---- 7 road lines (transparent). Paint wear follows the real asphalt grain of Road013A, so it looks scuffed, not spotted.
M = 256
yy, xx = np.mgrid[0:S, 0:S].astype(np.float32)


def stripe(x0, w, y0=None, y1=None):
    m = (xx >= x0 * M) & (xx < (x0 + w) * M)
    if y0 is not None:
        m &= (yy >= y0 * M) & (yy < y1 * M)
    return m.astype(np.float32)


yel = stripe(0.35, 0.10) + stripe(0.55, 0.10)  # double yellow 10 + 10 + 10 cm
dash = stripe(1.45, 0.10, 1.0, 3.0)            # dashed white, 2 m on / 2 m off
edge_l = stripe(2.45, 0.10)                    # continuous white edge
zebra = stripe(3.30, 0.40, 0.5, 3.5)           # crossing bar 40 cm x 3 m
paint = np.clip(blur_wrap(np.clip(yel + dash + edge_l + zebra, 0, 1), 0.7) * 1.1, 0, 1)
asp = resize(load("Road013A", "Color"), S, S).mean(-1)
grain = (asp - blur_wrap(asp, 6)) / (asp.std() + 1e-3)       # local rough spots of the road
worn = 0.55 * noise(S, S, 70) + 0.45 * noise(S, S, 18)       # where tyres pass more
holes = np.clip((worn - 0.6) * 1.2 - grain * 0.8, 0, 1)
holes = np.clip(blur_wrap(holes, 0.8) * 1.4, 0, 1)
alpha = paint * (1 - holes) * (0.9 + 0.06 * np.clip(noise(S, S, 40), -2, 2))
YEL, WHT = np.array([214, 172, 58], np.float32), np.array([228, 228, 220], np.float32)
is_y = (xx < M)[..., None]
base = np.where(is_y, YEL, WHT)
rgb = base * (1 - 0.06 * np.clip(noise(S, S, 60), -1.5, 1.5))[..., None]
rgba = np.dstack([np.clip(rgb, 0, 255), np.clip(alpha, 0, 1) * 255]).round().astype(np.uint8)
Image.fromarray(rgba, "RGBA").save(f"{OUT}/T_Road_Lines.png", optimize=True)
print("ok")
