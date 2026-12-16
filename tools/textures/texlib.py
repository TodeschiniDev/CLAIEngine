"""Shared helpers of the texture programs: CC0 photo loading, seamless noise, recolouring, saving colour + _N + _R.
Everything wraps at the edges, so every result tiles. Photos: ambientCG originals kept in inbox/REQ-NN/fonte/."""
import os

import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
WHERE = {"Concrete032": "REQ-01", "Ground103": "REQ-01", "PaintedMetal004": "REQ-02", "Metal016": "REQ-02", "Wood092": "REQ-02"}


def photo(asset, kind="Color", size=1024, turn=0):
    """0..1 array, seamless. kind: Color, NormalGL, Roughness, Displacement."""
    mode = "RGB" if kind in ("Color", "NormalGL") else "L"
    im = Image.open(f"{ROOT}/inbox/{WHERE[asset]}/fonte/{asset}/{asset}_2K-JPG_{kind}.jpg").convert(mode)
    a = np.asarray(im.resize((size, size), Image.LANCZOS), np.float32) / 255
    return np.rot90(a, turn).copy() if turn else a


def _gauss(h, w, px):
    py, qx = px if isinstance(px, tuple) else (px, px)
    fy, fx = np.fft.fftfreq(h)[:, None], np.fft.fftfreq(w)[None, :]
    return np.exp(-2 * np.pi ** 2 * ((fx * qx) ** 2 + (fy * py) ** 2))


def blur(a, px):
    """Wrapped blur; px may be (vertical, horizontal)."""
    g = _gauss(a.shape[0], a.shape[1], px)
    return np.real(np.fft.ifft2(np.fft.fft2(a, axes=(0, 1)) * (g[..., None] if a.ndim == 3 else g), axes=(0, 1)))


def noise(rng, px, size=1024):
    """Wrapped smooth noise, mean 0, std 1; px may be (vertical, horizontal)."""
    n = blur(rng.standard_normal((size, size)), px)
    return (n - n.mean()) / n.std()


def unit(a):
    return (a - a.mean()) / (a.std() + 1e-9)


def detail(asset, size=1024, turn=0, fine=1.0, big=160, flat=0.7):
    """Light and dark of a photo as mean 0, std 1: finest grain softened, big clouds (visible repetition) weakened."""
    lum = blur(photo(asset, "Color", size, turn).mean(-1), fine)
    return unit(lum - flat * blur(lum, big))


def tint(colour, shade):
    """Colour 0..255 times a shade field (1 = as given)."""
    return np.asarray(colour, np.float64)[None, None, :] * shade[..., None]


def mix(a, b, t):
    return a * (1 - t[..., None]) + b * t[..., None]


def line(pos, period, half, size=1024, soft=1.0):
    """0..1 stripe profile centred on pos (pixels), repeating every `period`, `half` pixels each side."""
    d = np.abs((np.arange(size) - pos + period / 2) % period - period / 2)
    return np.clip((half + soft - d) / soft, 0, 1)


def save(folder, name, rgb, height, rough, strength=1.0):
    """Writes name.png, name_N.png (OpenGL, from the height in pixels) and name_R.png (0 smooth .. 1 rough)."""
    os.makedirs(folder, exist_ok=True)
    gx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * 0.5 * strength
    gy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * 0.5 * strength
    n = np.stack([-gx, gy, np.ones_like(gx)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    for arr, suffix in ((rgb, ""), ((n * 0.5 + 0.5) * 255, "_N"), (np.broadcast_to(rough, height.shape) * 255, "_R")):
        Image.fromarray(np.clip(arr, 0, 255).round().astype(np.uint8)).save(f"{folder}/{name}{suffix}.png", optimize=True)
