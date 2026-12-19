"""Shape of the balaclava, read off the orthographic views of inbox/proposta-de-personagem/balaclava.jpg, in that picture's pixels:
dx = from the middle of the front view (773), py = height (down), sp = side view (the face to the left). No Blender here: the mesh
(gear_head.py) and its textures (tools/textures/cowl_textures.py) both use it."""
import numpy as np

PX = 0.0018  # metres a pixel: top of the head to chin 26 cm, as in the full figure
MID, SIDE, TOP = 773, 932, 170


def metres(dx, py, sp):
    return np.stack(np.broadcast_arrays(np.asarray(dx, float) * PX, 1.815 - (np.asarray(py, float) - TOP) * PX, (SIDE - np.asarray(sp, float)) * PX + .005), -1)


# py, half width, front, back (under the mask the cloth is drawn in, so nothing comes through it)
COWL = np.array([(170, 0, 932, 934), (170.5, 8, 923, 943), (172, 15, 914, 952), (175, 22, 906, 960), (178, 28, 899, 966), (184, 35, 890, 973), (190, 39.5, 884, 978),
                 (196, 42.5, 880, 982), (202, 45, 877, 985), (208, 46.5, 875, 987), (214, 47.5, 873.5, 988), (220, 48, 872.5, 989), (232, 48, 872, 989), (244, 47.5, 872.5, 987),
                 (250, 47, 873, 985), (256, 46, 874.5, 983), (262, 45, 878, 981), (274, 42.5, 886, 977), (292, 37, 890, 976), (314, 32, 896, 976)], float)
COLLAR = np.array([(244, 40, 892, 981), (262, 41, 892, 978.5), (280, 40.5, 894, 977), (292, 39, 897, 977.5), (304, 38, 900, 981), (310, 39.5, 901, 983), (316, 43, 901, 986), (322, 46.5, 902, 988),
                   (328, 48, 903, 991), (340, 48.5, 904, 992), (356, 48.5, 905, 992)], float)


def ring(table, a, py):
    """dx, sp of a ring's point; a = degrees from the front toward +x."""
    a = np.radians(np.asarray(a, float))
    w, f, b = (np.interp(py, table[:, 0], table[:, k]) for k in (1, 2, 3))
    s, c = np.sin(a), np.cos(a)
    e = np.where(c > 0, 1.85, 2.2)  # the face a little pointed, the back round
    k = (np.abs(s) ** e + np.abs(c) ** e) ** (-1 / e)
    mid = 932.0
    return s * k * w, mid - c * k * np.where(c > 0, mid - f, b - mid)


ANGLES = np.array([0, 40, 65, 90, 125, 180.0])


def away(a):
    return np.abs((np.asarray(a, float) + 180) % 360 - 180)


def eased(a, heights):
    """Between the heights at ANGLES, without corners."""
    fine = np.arange(-60, 241.0)
    h = np.interp(np.abs((fine + 180) % 360 - 180), ANGLES, heights)
    k = np.exp(-(np.arange(-30, 31) / 12.0) ** 2)
    return np.interp(away(a), fine, np.convolve(np.pad(h, 30, mode="edge"), k / k.sum(), "valid"))


def cowl_edge(a):
    """Height of the cowl's lower edge: the seam round the back of the head, then under the jaw."""
    return eased(a, [313, 306, 290, 275, 265, 260.5])


def hem(a):
    """Height of the collar's lower edge."""
    return eased(a, [355, 347, 333, 323, 326, 328])


# the dome's rows are close together in height: the texture goes by the way along the surface
_rows = np.concatenate([COWL[:11, 0], np.arange(214, 316, 2.0)])
_dx, _sp = ring(COWL, np.full(len(_rows), 45.0), _rows)
_path = np.concatenate([[0], np.cumsum(np.sqrt(np.diff(_dx) ** 2 + np.diff(_rows) ** 2 + np.diff(_sp) ** 2))])
SPLIT = .36  # the picture: the collar below this, the cowl above


def cowl_v(py):
    return 1 - (1 - SPLIT - .01) * np.interp(py, _rows, _path) / _path[-1]


def cowl_py(v):
    return np.interp((1 - v) / (1 - SPLIT - .01) * _path[-1], _path, _rows)


def collar_v(t):
    """t: 0 at its top (inside the cowl), 1 at the hem."""
    return (SPLIT - .01) * (1 - np.asarray(t, float))


def collar_py(a, t):
    return 246 + (hem(a) - 246) * t


# the eyes' opening, right half from the nose up round the outside (dx, py)
EYES = [(0, 248.5), (5, 249.5), (10, 252.8), (15, 255.2), (20, 256), (25, 255.4), (30, 252.8), (34.5, 248), (37, 242), (37.3, 236), (35.5, 230.8), (31, 227.6), (22, 226.2), (10, 225.6), (0, 225.5)]


# how deep (sp) the bound edge lies at those points: on the mask over the nose and cheeks, on the cloth outside and above (None)
EYES_SP = [866.5, 867.8, 871.3, 874.6, 878, 881.8, 886.8, 892.5, 898, 897.5, 894, None, None, None, None]


def eyes_sp():
    return EYES_SP[:-1] + EYES_SP[::-1][:-1]


def eyes():
    return EYES[:-1] + [(-x, y) for x, y in reversed(EYES)][:-1]
