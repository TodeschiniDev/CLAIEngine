"""REQ-02: textures of the street props (painted metal, galvanized, wood, concrete, sign faces, drain grate), with _N and _R.
Usage: python tools/textures/req02_textures.py [out folder]   Default out: inbox/REQ-02. Prints "ok".
Concrete comes from the REQ-01 original (run fetch_ambientcg.py first); everything else is drawn here.
Tiled textures repeat every TILE metres (the models' UVs are in metres / TILE)."""
import os
import sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "inbox", "REQ-02")
os.makedirs(OUT, exist_ok=True)
RNG = np.random.default_rng(20261211)


def noise(h, w, size_px):
    f = np.fft.fft2(RNG.standard_normal((h, w)))
    fy, fx = np.fft.fftfreq(h)[:, None], np.fft.fftfreq(w)[None, :]
    n = np.real(np.fft.ifft2(f * np.exp(-(fx * fx + fy * fy) * (size_px * np.pi / 2) ** 2)))
    return (n - n.mean()) / n.std()


def scratches(h, w, count, length):
    """Thin light scratches, wrapped so the tile stays seamless (drawn 2x and shrunk: no jaggies)."""
    img = Image.new("L", (w * 2, h * 2), 0)
    d = ImageDraw.Draw(img)
    for _ in range(count):
        x, y = RNG.uniform(0, w * 2), RNG.uniform(0, h * 2)
        a = RNG.normal(0, 0.5) + RNG.choice([0, np.pi / 2])
        dx, dy = np.cos(a) * length * RNG.uniform(0.3, 1), np.sin(a) * length * RNG.uniform(0.3, 1)
        for ox in (-w * 2, 0, w * 2):
            for oy in (-h * 2, 0, h * 2):
                d.line([(x + ox, y + oy), (x + dx + ox, y + dy + oy)], fill=int(RNG.uniform(90, 255)), width=2)
    return np.asarray(img.resize((w, h), Image.LANCZOS), np.float32) / 255


def save(rgb, name, height=None, rough=None):
    Image.fromarray(np.clip(rgb, 0, 255).round().astype(np.uint8), "RGB").save(f"{OUT}/{name}.png", optimize=True)
    if height is not None:
        gx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * 1.5
        gy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * 1.5
        n = np.stack([-gx, gy, np.ones_like(gx)], -1)
        n /= np.linalg.norm(n, axis=-1, keepdims=True)
        Image.fromarray(((n * 0.5 + 0.5) * 255).round().astype(np.uint8), "RGB").save(f"{OUT}/{name}_N.png", optimize=True)
    if rough is not None:
        Image.fromarray((np.clip(rough, 0, 1) * 255).round().astype(np.uint8), "L").save(f"{OUT}/{name}_R.png", optimize=True)


FONTE = os.path.join(ROOT, "inbox", "REQ-02", "fonte")  # ambientCG CC0 originals (fetch_ambientcg.py)


def photo(asset, kind, size, mode="RGB"):
    im = Image.open(f"{FONTE}/{asset}/{asset}_2K-JPG_{kind}.jpg").convert(mode)
    return np.asarray(im.resize((size, size), Image.LANCZOS), np.float32)


def blur_wrap(a, px):
    f = np.fft.fft2(a, axes=(0, 1))
    fy, fx = np.fft.fftfreq(a.shape[0])[:, None], np.fft.fftfreq(a.shape[1])[None, :]
    g = np.exp(-2 * (np.pi * px) ** 2 * (fx * fx + fy * fy))
    return np.real(np.fft.ifft2(f * (g[..., None] if a.ndim == 3 else g), axes=(0, 1)))


def save_maps(rgb, name, normal_gl, rough):
    """Colour, the photo's own normal map (OpenGL) and roughness (0..1)."""
    Image.fromarray(np.clip(rgb, 0, 255).round().astype(np.uint8), "RGB").save(f"{OUT}/{name}.png", optimize=True)
    Image.fromarray(np.clip(normal_gl, 0, 255).round().astype(np.uint8), "RGB").save(f"{OUT}/{name}_N.png", optimize=True)
    Image.fromarray((np.clip(rough, 0, 1) * 255).round().astype(np.uint8), "L").save(f"{OUT}/{name}_R.png", optimize=True)


def painted_metal(name, colour, size=1024, wear=0.3):
    """PaintedMetal004 (red paint, scratches and chips down to bare steel) repainted in `colour`.
    Bare steel = the unsaturated pixels; `wear` keeps that share of it (the REQ asks for light wear). Tile = 1 m."""
    c = photo("PaintedMetal004", "Color", size)
    sat = (c.max(-1) - c.min(-1)) / (c.max(-1) + 1)
    mask = np.clip((0.45 - sat) / 0.25, 0, 1)
    bare = mask * wear
    lum = blur_wrap(c.mean(-1), 1.5)  # no fine dots: they shimmer
    paint_lum = lum[mask < 0.05].mean()
    shade = np.clip(1 + (lum - paint_lum) / paint_lum * 0.3 * (1 - mask), 0.85, 1.15)
    paint = np.asarray(colour, np.float32)[None, None, :] * shade[..., None]
    steel = np.array([128, 130, 132], np.float32)[None, None, :] * (lum / lum[mask > 0.5].mean())[..., None]
    rgb = paint * (1 - bare[..., None]) + steel * bare[..., None]
    n = photo("PaintedMetal004", "NormalGL", size)
    n = 127.5 + (n - 127.5) * np.array([1, 1, 0])[None, None, :] * (0.4 + 0.6 * bare[..., None]) + np.array([0, 0, 127.5])
    rough = photo("PaintedMetal004", "Roughness", size, "L") / 255
    save_maps(rgb, name, n, rough * (1 - bare) + 0.35 * bare)


painted_metal("T_Street_Metal_Graphite", (58, 61, 64))
painted_metal("T_Street_Metal_Green", (40, 66, 52))
painted_metal("T_Street_Metal_Red", (148, 34, 30), 512)

# galvanized steel (sign pole): Metal016, toned down to zinc grey; tile = 1 m
S = 1024
c = photo("Metal016", "Color", S)
lum = c.mean(-1)
rgb = np.array([150, 154, 152], np.float32)[None, None, :] * (1 + (lum - lum.mean()) / lum.mean() * 0.6)[..., None]
save_maps(rgb, "T_Street_Metal_Galvanized", photo("Metal016", "NormalGL", S), photo("Metal016", "Roughness", S, "L") / 255)

# wood slats (bench, bus stop bench): Wood092, turned so the grain runs along X (u); tile = 1 m
c = np.rot90(photo("Wood092", "Color", S))
n = np.rot90(photo("Wood092", "NormalGL", S))
n = np.stack([255 - n[..., 1], n[..., 0], n[..., 2]], -1)  # the normals turn with the image (OpenGL: green up)
save_maps(c, "T_Street_Wood", n, np.rot90(photo("Wood092", "Roughness", S, "L")) / 255)

# concrete (bollard base, bus stop): REQ-01 original, light grey; tile = 2 m
src = os.path.join(ROOT, "inbox", "REQ-01", "fonte", "Concrete032", "Concrete032_2K-JPG_Color.jpg")
c = np.asarray(Image.open(src).convert("RGB").resize((S, S), Image.LANCZOS), np.float32)
lum = c.mean(-1)
c = np.array([165, 164, 158], np.float32)[None, None, :] * (1 + (lum - lum.mean()) / lum.mean())[..., None]
save(c, "T_Street_Concrete", height=(lum - lum.mean()) / 40, rough=np.full((S, S), 0.85))

# sign faces: one 512 px square each. Top-left speed 40, top-right crosswalk, bottom-left no parking, bottom-right back.
SG = Image.new("RGB", (1024, 1024), (150, 154, 152))
d = ImageDraw.Draw(SG)
RED, BLUE, WHITE, BLACK = (196, 30, 36), (20, 72, 160), (240, 240, 236), (25, 25, 25)
m = 6  # margin, so filtering never reaches the neighbour


def disc(cx, cy, r, fill):
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=fill)


disc(256, 256, 256 - m, RED)
disc(256, 256, 200, WHITE)
font = ImageFont.truetype("C:/Windows/Fonts/arialbd.ttf", 230)
d.text((256, 262), "40", fill=BLACK, font=font, anchor="mm")
# crosswalk: blue square, white triangle, black walker on stripes
d.rectangle([512 + m, m, 1024 - m, 512 - m], fill=BLUE)
d.polygon([(768, 70), (980, 440), (556, 440)], fill=WHITE)
for i in range(5):
    d.rectangle([640 + i * 50, 400, 662 + i * 50, 425], fill=BLACK)
disc(768, 190, 22, BLACK)
d.line([(768, 215), (758, 300)], fill=BLACK, width=26)
d.line([(758, 300), (720, 385)], fill=BLACK, width=20)
d.line([(758, 300), (800, 380)], fill=BLACK, width=20)
d.line([(764, 235), (720, 280)], fill=BLACK, width=16)
d.line([(764, 235), (812, 270)], fill=BLACK, width=16)
# no parking: blue disc, red ring, one red stripe
disc(256, 768, 256 - m, RED)
disc(256, 768, 200, BLUE)
d.line([(256 - 145, 768 - 145), (256 + 145, 768 + 145)], fill=RED, width=56)
sg = np.asarray(SG, np.float32)
sg *= (1 + 0.02 * noise(1024, 1024, 60))[..., None]  # faint weathering
save(sg, "T_Street_Signs", rough=np.full((1024, 1024), 0.4))

# drain grate: cast iron with dark slots. Mapped once on the 0.9 x 0.4 m top (512 x 512, stretched in x by 2.25).
G = 512
gx, gy = np.meshgrid(np.arange(G), np.arange(G))
frame = (gx < 20) | (gx > G - 21) | (gy < 40) | (gy > G - 41)
slot = (~frame) & ((gx % 38) > 17) & (gy > 60) & (gy < G - 60)
iron = np.array([62, 60, 58], np.float32)[None, None, :] * (1 + 0.06 * noise(G, G, 40))[..., None]
iron[slot] = (14, 13, 12)
save(iron, "T_Street_Drain", height=np.where(slot, -1.0, 0.0), rough=np.where(slot, 0.9, 0.55))
print("ok")
